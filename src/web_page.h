#pragma once

#include <Arduino.h>

static const char kIndexHtml[] PROGMEM = R"CTHTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#101010">
<title>BambuTagger-LabelBuddy · BambuTagger</title>
<link rel="icon" type="image/svg+xml" href="/favicon.svg">
<link rel="alternate icon" type="image/x-icon" href="/favicon.ico">
<link rel="apple-touch-icon" href="/assets/apple-touch-icon.png">
<style>
:root{
  --bg:#101010; --bg-deep:#0b0c0c; --panel:#161818; --panel-2:#1b1e1d; --panel-3:#202524;
  --line:rgba(255,255,255,.08); --line-strong:rgba(255,255,255,.15);
  --text:#f5f5f5; --text-soft:#c7d1cd; --muted:#8c9a95; --muted-2:#69756f;
  --accent:#2bd1a7; --accent-strong:#46e3bd; --accent-ink:#071c17;
  --accent-soft:rgba(43,209,167,.11); --accent-line:rgba(43,209,167,.42);
  --warning:#f5b955; --danger:#ff6b7a; --success:#2bd1a7;
  --radius-xl:30px; --radius-lg:22px; --radius-md:16px; --radius-sm:12px;
  --font:'Poppins','Segoe UI',system-ui,-apple-system,sans-serif;
  --mono:ui-monospace,'Cascadia Code','SFMono-Regular',Consolas,monospace;
  --sidebar-w:252px; --preview-w:372px; --shadow-card:0 22px 54px rgba(0,0,0,.28);
}
*,*::before,*::after{box-sizing:border-box}
html{color-scheme:dark;scroll-behavior:smooth}
body{
  margin:0;min-height:100vh;font-family:var(--font);font-size:14px;line-height:1.5;color:var(--text);
  background:radial-gradient(900px 520px at 82% -8%,rgba(43,209,167,.08),transparent 62%),
             radial-gradient(700px 420px at 8% 108%,rgba(43,209,167,.045),transparent 60%),var(--bg);
  -webkit-font-smoothing:antialiased;text-rendering:optimizeLegibility;
}
::selection{background:rgba(43,209,167,.3)}
a{color:inherit}
button,input,select,textarea{font-family:inherit}
h1,h2,h3,h4,p{margin:0}
code{font-family:var(--mono);font-size:.92em;background:rgba(255,255,255,.07);padding:1px 6px;border-radius:6px;color:#d9e6e1}
::-webkit-scrollbar{width:10px;height:10px}::-webkit-scrollbar-track{background:transparent}
::-webkit-scrollbar-thumb{background:rgba(255,255,255,.12);border-radius:999px;border:3px solid transparent;background-clip:content-box}
::-webkit-scrollbar-thumb:hover{background:rgba(255,255,255,.22);background-clip:content-box;border:3px solid transparent}
.hidden{display:none !important}

/* App shell */
.app{display:flex;min-height:100vh}
.sidebar{
  width:var(--sidebar-w);flex-shrink:0;position:sticky;top:0;height:100vh;display:flex;flex-direction:column;
  padding:26px 18px 20px;border-right:1px solid var(--line);background:rgba(12,14,14,.72);backdrop-filter:blur(18px);z-index:20;
}
.brand{display:inline-flex;align-items:center;gap:11px;text-decoration:none;padding:2px 8px}
.brand-logo{width:38px;height:auto;flex-shrink:0;display:block;filter:drop-shadow(0 6px 16px rgba(43,209,167,.22))}
.brand-copy{display:flex;flex-direction:column;line-height:1.05}
.brand-name{font-size:16.5px;font-weight:600;letter-spacing:-.015em;color:var(--text)}
.brand-sub{margin-top:5px;font-size:9.5px;font-weight:700;letter-spacing:.24em;color:var(--accent)}
.nav{display:flex;flex-direction:column;gap:5px;margin-top:38px}
.nav-item{
  display:flex;align-items:center;gap:12px;padding:11px 16px;border-radius:999px;color:var(--muted);text-decoration:none;
  font-size:13.5px;font-weight:500;transition:background .18s ease,color .18s ease;
}
.nav-item svg{flex-shrink:0}
.nav-item:hover{color:var(--text);background:rgba(255,255,255,.05)}
.nav-item.is-active{background:var(--accent);color:var(--accent-ink);font-weight:600;box-shadow:0 10px 26px rgba(43,209,167,.22)}
.sidebar-foot{margin-top:auto;display:flex;flex-direction:column;gap:12px}
.device-card{display:flex;flex-direction:column;gap:7px;padding:14px;border-radius:18px;background:var(--panel);border:1px solid var(--line);font-size:12.5px}
.device-card-top{display:flex;align-items:center;gap:8px}
.conn-dot{width:8px;height:8px;border-radius:50%;background:var(--muted-2);flex-shrink:0}
.conn-dot.is-on{background:var(--accent);box-shadow:0 0 0 4px rgba(43,209,167,.16)}
.conn-dot.is-demo{background:var(--warning);box-shadow:0 0 0 4px rgba(245,185,85,.16)}
.conn-dot.is-off{background:var(--danger);box-shadow:0 0 0 4px rgba(255,107,122,.16)}
.device-card-title{font-weight:600;font-size:13px}
.device-card-sub{color:var(--muted);font-size:11.5px;overflow-wrap:anywhere}
.sidebar-credit{text-align:center;font-size:11px;color:var(--muted-2)}
.sidebar-credit a{color:var(--muted);text-decoration:none}
.sidebar-credit a:hover{color:var(--accent)}

.main-col{flex:1;min-width:0;display:flex;flex-direction:column}
.mobile-bar,.mobile-nav{display:none}
.content-wrap{width:100%;max-width:1460px;margin:0 auto;padding:30px 32px 22px;display:flex;align-items:flex-start;gap:26px;flex:1}
.content{flex:1;min-width:0;display:flex;flex-direction:column;gap:22px;animation:pageIn .28s ease both}
@keyframes pageIn{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.preview-col{width:var(--preview-w);flex-shrink:0}
.preview-sticky{position:sticky;top:22px}
.site-footer{display:flex;flex-wrap:wrap;justify-content:center;gap:6px 10px;padding:16px 24px 22px;font-size:11.5px;color:var(--muted-2)}
.site-footer a{color:var(--muted);text-decoration:none}.site-footer a:hover{color:var(--accent)}.footer-sep{opacity:.5}

/* Pages and typography */
.page{display:flex;flex-direction:column;gap:22px;animation:pageIn .28s ease both}
.page.hidden{display:none}
.page-header{display:flex;align-items:flex-end;justify-content:space-between;gap:20px;padding:8px 2px 4px}
.page-header-copy{max-width:780px}
.eyebrow{font-size:11px;font-weight:700;letter-spacing:.17em;text-transform:uppercase;color:var(--accent)}
.page-title{margin-top:12px;font-size:clamp(30px,3.1vw,44px);line-height:1.08;font-weight:600;letter-spacing:-.025em;color:var(--text)}
.page-title .accent{color:var(--accent)}
.page-lead{margin-top:14px;max-width:680px;color:var(--text-soft);font-size:14.5px;line-height:1.65}
.accent{color:var(--accent)}.muted{color:var(--muted)}.mono{font-family:var(--mono);font-size:12px;letter-spacing:-.01em}
.small{font-size:12px}.inline-flex{display:inline-flex;align-items:center;gap:8px}.gap-sm{gap:10px}

/* Banners and notices */
.banner{
  display:flex;align-items:center;gap:10px;padding:11px 16px;font-size:12.5px;line-height:1.55;color:#f3e2bf;
  background:linear-gradient(90deg,rgba(245,185,85,.13),rgba(245,185,85,.04));border:1px solid rgba(245,185,85,.22);border-radius:14px;
}
.banner .dot{width:7px;height:7px;border-radius:50%;background:var(--warning);box-shadow:0 0 0 4px rgba(245,185,85,.18);flex-shrink:0}
.banner b{color:#ffe8c2}
.notice{display:flex;gap:11px;align-items:flex-start;padding:14px 16px;border-radius:16px;background:rgba(43,209,167,.07);border:1px solid rgba(43,209,167,.24);margin-top:16px}
.notice.is-warn{background:rgba(245,185,85,.07);border-color:rgba(245,185,85,.26)}
.notice .ico{width:22px;height:22px;border-radius:50%;flex-shrink:0;display:grid;place-items:center;background:rgba(43,209,167,.16);color:var(--accent);margin-top:1px}
.notice.is-warn .ico{background:rgba(245,185,85,.16);color:var(--warning)}
.notice strong{display:block;font-size:13.5px;font-weight:600;color:var(--text)}
.notice span{display:block;margin-top:3px;font-size:12.5px;line-height:1.6;color:var(--text-soft)}

/* Cards */
.card{
  position:relative;padding:24px 26px;border-radius:var(--radius-lg);
  background:linear-gradient(180deg,rgba(255,255,255,.03),rgba(255,255,255,0) 140px),var(--panel);
  border:1px solid var(--line);box-shadow:var(--shadow-card);min-width:0;
}
.card-head{display:flex;align-items:flex-start;justify-content:space-between;gap:16px;margin-bottom:18px}
.card-title{margin-top:6px;font-size:18px;font-weight:600;letter-spacing:-.015em}
.card-sub{margin-top:6px;max-width:640px;color:var(--muted);font-size:12.5px;line-height:1.6}
.card-action{flex-shrink:0}
.card-text{color:var(--text-soft);font-size:13.5px;line-height:1.65}
.two-col{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:22px;align-items:start}
.stack-col{display:flex;flex-direction:column;gap:22px;min-width:0}
.hero-card{background:linear-gradient(180deg,rgba(255,255,255,.035),rgba(255,255,255,0) 180px),linear-gradient(135deg,rgba(43,209,167,.055),rgba(22,24,24,.96) 42%),var(--panel)}
.hero-top{display:flex;align-items:flex-start;justify-content:space-between;gap:16px}
.hero-title{margin-top:6px;font-size:23px;font-weight:600;letter-spacing:-.02em}
.hero-meta{margin-top:5px;color:var(--muted);font-size:12.5px}
.hero-actions{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:18px}
.test-msg{font-size:12px;color:var(--muted);line-height:1.5}
.facts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 30px;margin-top:16px}
.fact{display:flex;justify-content:space-between;align-items:baseline;gap:14px;padding:11px 0;border-top:1px solid var(--line);min-width:0}
.fact .k{color:var(--muted);font-size:12.5px;flex-shrink:0}
.fact .v{font-size:13px;font-weight:600;text-align:right;min-width:0;overflow-wrap:anywhere}
.kv-table{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 30px}
.kv-row{display:flex;justify-content:space-between;align-items:baseline;gap:14px;padding:12px 0;border-top:1px solid var(--line);min-width:0}
.kv-row.full{grid-column:1/-1}
.kv-row .k{color:var(--muted);font-size:12.5px;flex-shrink:0}
.kv-row .v{font-size:13px;font-weight:600;text-align:right;min-width:0;overflow-wrap:anywhere}
.kv-row .v.left{text-align:left}
.state{font-weight:600}.state.ok{color:var(--accent)}.state.warn{color:var(--warning)}.state.err{color:#ff9ba6}.state.busy{color:var(--warning)}

/* Stats */
.stat-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
.stat-tile{padding:16px 18px;border-radius:var(--radius-md);background:linear-gradient(180deg,rgba(255,255,255,.035),rgba(255,255,255,.01)),var(--panel);border:1px solid var(--line);min-width:0;box-shadow:var(--shadow-card)}
.stat-label{font-size:10px;font-weight:700;letter-spacing:.11em;text-transform:uppercase;color:var(--muted-2)}
.stat-value{margin-top:5px;font-size:27px;font-weight:600;line-height:1.12;letter-spacing:-.02em;color:var(--accent);overflow-wrap:anywhere}
.stat-value.neutral{color:var(--text)}
.stat-value.danger{color:#ff9ba6}
.stat-sub{margin-top:4px;font-size:11.5px;color:var(--muted)}

/* Buttons */
.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:8px;height:42px;padding:0 20px;border-radius:999px;
  border:1px solid transparent;font-size:13.5px;font-weight:600;line-height:1;color:var(--text);background:transparent;cursor:pointer;
  text-decoration:none;white-space:nowrap;transition:background .18s ease,border-color .18s ease,transform .18s ease,box-shadow .18s ease,color .18s ease;
}
.btn svg{flex-shrink:0}
.btn-sm{height:34px;padding:0 14px;font-size:12px;gap:6px}
.btn-lg{height:50px;padding:0 26px;font-size:14.5px}
.btn-primary{background:var(--accent);color:var(--accent-ink);border-color:var(--accent);box-shadow:0 8px 24px rgba(43,209,167,.2)}
.btn-primary:hover:not(:disabled){background:var(--accent-strong);border-color:var(--accent-strong);transform:translateY(-1px)}
.btn-ghost{border-color:var(--line-strong);color:var(--text)}
.btn-ghost:hover:not(:disabled){background:rgba(255,255,255,.06)}
.btn-outline{border-color:rgba(43,209,167,.42);color:var(--text)}
.btn-outline:hover:not(:disabled){background:var(--accent-soft);border-color:var(--accent)}
.btn-danger-ghost{background:rgba(255,107,122,.08);border-color:rgba(255,107,122,.3);color:#ff9ba6}
.btn-danger-ghost:hover:not(:disabled){background:rgba(255,107,122,.16)}
.btn:disabled{opacity:.45;cursor:not-allowed;transform:none;box-shadow:none}
.btnrow{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:16px}
.link-btn{display:inline-flex;align-items:center;gap:6px;padding:0;border:none;background:none;color:var(--accent);font-size:12.5px;font-weight:500;cursor:pointer;text-decoration:none}
.link-btn:hover{text-decoration:underline}

/* Badges */
.badge{display:inline-flex;align-items:center;gap:6px;padding:5px 11px;border-radius:999px;border:1px solid var(--line-strong);font-size:10px;font-weight:700;letter-spacing:.09em;text-transform:uppercase;white-space:nowrap;line-height:1.25;color:var(--text-soft);background:rgba(255,255,255,.03)}
.badge-dot{width:6px;height:6px;border-radius:50%;background:currentColor;flex-shrink:0}
.badge-accent{color:var(--accent);border-color:var(--accent-line);background:var(--accent-soft)}
.badge-warning{color:var(--warning);border-color:rgba(245,185,85,.35);background:rgba(245,185,85,.1)}
.badge-danger{color:#ff9ba6;border-color:rgba(255,107,122,.35);background:rgba(255,107,122,.1)}
.badge-muted{color:var(--muted);border-color:var(--line)}
.badge-neutral{color:var(--text-soft);border-color:var(--line-strong)}

/* Forms */
.field{display:flex;flex-direction:column;gap:6px;min-width:0;margin-bottom:14px}
.field:last-child{margin-bottom:0}
.field-label{display:block;font-size:12px;font-weight:500;color:var(--text-soft);margin:0}
.field-hint{margin:0;font-size:11.5px;line-height:1.55;color:var(--muted)}
.input{
  width:100%;padding:11px 14px;border-radius:12px;border:1px solid var(--line);background:#0d100f;color:var(--text);
  font-size:13.5px;outline:none;transition:border-color .18s ease,box-shadow .18s ease;min-width:0;
}
.input::placeholder{color:var(--muted-2)}
.input:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(43,209,167,.14)}
select.input{
  appearance:none;-webkit-appearance:none;padding-right:36px;cursor:pointer;
  background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='8' viewBox='0 0 12 8'%3E%3Cpath fill='none' stroke='%238c9a95' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round' d='M1 1.5 6 6.5 11 1.5'/%3E%3C/svg%3E");
  background-repeat:no-repeat;background-position:right 14px center;
}
.form-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px 16px;margin-bottom:14px}
.form-grid.g3{grid-template-columns:repeat(3,minmax(0,1fr))}
.form-grid.g4{grid-template-columns:repeat(4,minmax(0,1fr))}
.inline-row{display:flex;gap:8px;align-items:center}
.inline-row .input{flex:1 1 auto}
.check{display:flex;gap:10px;align-items:flex-start;margin-top:12px;font-size:13px;color:var(--text-soft);line-height:1.5;cursor:pointer}
.check input{width:17px;height:17px;margin:2px 0 0;accent-color:var(--accent);flex-shrink:0}
.check small{display:block;color:var(--muted);font-size:11.5px;margin-top:2px;line-height:1.55}
.hint-box{margin-top:14px;padding:11px 13px;border-radius:12px;background:rgba(255,255,255,.03);border:1px solid var(--line);font-size:12px;line-height:1.6;color:var(--muted)}
.hint-box b{color:var(--text-soft);font-weight:600}
.savebar{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.savebar .msg{font-size:12.5px;color:var(--muted);flex:1 1 180px;min-width:0;overflow-wrap:anywhere}
.savebar .msg.err{color:#ff9ba6}.savebar .msg.ok{color:var(--accent)}

/* Progress, log, misc */
.progress{height:8px;border-radius:999px;background:rgba(255,255,255,.07);overflow:hidden}
.progress-fill{height:100%;width:0;border-radius:999px;background:linear-gradient(90deg,var(--accent),var(--accent-strong));transition:width .25s ease}
.res-row{display:flex;flex-direction:column;gap:7px;margin-bottom:16px}
.res-row:last-child{margin-bottom:0}
.res-head{display:flex;justify-content:space-between;gap:12px;align-items:baseline;font-size:12.5px;color:var(--text-soft)}
.res-head span{color:var(--muted);font-size:12px}
.log-view{height:250px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;margin:0;padding:13px 14px;border-radius:14px;background:#0b0e0d;border:1px solid var(--line);font-family:var(--mono);font-size:11.5px;line-height:1.6;color:#c7d1cd}
.ota-versions{display:flex;gap:28px;flex-wrap:wrap;margin:16px 0 4px}
.ota-ver > span{display:block;font-size:10.5px;font-weight:600;letter-spacing:.08em;text-transform:uppercase;color:var(--muted-2)}
.ota-ver strong{display:block;margin-top:2px;font-size:19px;font-weight:600;color:var(--text)}
.ota-ver strong .state{font-size:13px;font-weight:600;line-height:1.45}
.ota-status-row{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin-top:10px}
.ota-card .progress{margin-top:14px}
.ota-actions{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin-top:16px}
.ota-note{display:flex;gap:11px;align-items:flex-start;margin-top:18px;padding:13px 15px;border-radius:14px;background:rgba(43,209,167,.06);border:1px solid rgba(43,209,167,.2);font-size:12px;line-height:1.6;color:var(--text-soft)}
.ota-note svg{flex-shrink:0;color:var(--accent);margin-top:1px}
.copy-row{display:flex;gap:9px;align-items:center;flex-wrap:wrap}
.copy-row .addr{font-family:var(--mono);font-size:13px;padding:8px 11px;border-radius:10px;background:#0d100f;border:1px solid var(--line);color:#d9e6e1;flex:1 1 190px;min-width:0;overflow-wrap:anywhere}
.guide-list{display:flex;flex-direction:column;gap:13px;margin-top:4px}
.guide-step{display:flex;gap:12px;align-items:flex-start}
.guide-step .step-num{width:30px;height:30px;border-radius:50%;flex:0 0 30px;display:flex;align-items:center;justify-content:center;padding:0;margin:0;background:var(--accent-soft);border:1px solid var(--accent-line);color:var(--accent);font-family:var(--mono);font-size:12.5px;font-weight:700;line-height:1;text-align:center}
.guide-step .step-num svg{display:block;width:15px;height:15px;flex:0 0 auto;margin:0}
.guide-step strong{display:block;font-size:13.5px;font-weight:600;color:var(--text)}
.guide-step > div > span{display:block;margin-top:2px;font-size:12.5px;line-height:1.6;color:var(--muted)}
.table-wrap{overflow-x:auto;margin-top:8px}
table.tbl{width:100%;border-collapse:collapse;font-size:12.5px}
table.tbl th{text-align:left;padding:8px 10px 8px 0;font-size:10.5px;font-weight:600;letter-spacing:.08em;text-transform:uppercase;color:var(--muted-2);border-bottom:1px solid var(--line)}
table.tbl td{padding:9px 10px 9px 0;border-top:1px solid var(--line);color:var(--text-soft);vertical-align:top}
table.tbl tr:first-child td{border-top:0}
.chips{display:flex;gap:7px;flex-wrap:wrap;margin-top:12px}
.chip{padding:5px 10px;border-radius:999px;background:rgba(255,255,255,.04);border:1px solid var(--line);font-size:11.5px;color:var(--text-soft)}

/* Live status rail */
.preview-card{display:flex;flex-direction:column;gap:15px;padding:20px;border-radius:var(--radius-xl);background:linear-gradient(180deg,#1b1f1e,#141716);border:1px solid var(--line);box-shadow:0 30px 70px rgba(0,0,0,.35)}
.preview-head{display:flex;align-items:flex-start;justify-content:space-between;gap:10px}
.preview-kicker{font-size:9.5px;font-weight:700;letter-spacing:.2em;color:var(--muted-2);text-transform:uppercase}
.preview-title{margin-top:3px;font-size:16px;font-weight:600;letter-spacing:-.01em}
.preview-divider{height:1px;background:var(--line)}
.preview-note{font-size:11.5px;line-height:1.6;color:var(--muted)}
.gw-flow{display:flex;flex-direction:column;gap:6px;margin:2px 0 4px}
.gw-node{display:flex;align-items:center;gap:10px;padding:10px 12px;border-radius:var(--radius-sm);background:var(--panel-2);border:1px solid var(--line);min-width:0}
.gw-node-icon{display:inline-flex;align-items:center;justify-content:center;width:34px;height:34px;border-radius:10px;background:var(--panel-3);color:var(--muted);flex-shrink:0}
.gw-node.is-on .gw-node-icon{background:var(--accent-soft);color:var(--accent)}
.gw-node.is-mid .gw-node-icon{background:rgba(245,185,85,.12);color:var(--warning)}
.gw-node.is-off .gw-node-icon{background:rgba(255,107,122,.12);color:var(--danger)}
.gw-node-copy{display:flex;flex-direction:column;min-width:0}
.gw-node-copy strong{font-size:13px;color:var(--text)}
.gw-node-copy span{font-size:11.5px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.gw-link-line{display:flex;align-items:center;justify-content:center;gap:8px;height:14px;color:var(--muted-2)}
.gw-link-line::before,.gw-link-line::after{content:'';width:1px;height:100%;background:var(--line-strong)}
.gw-link-dot{width:5px;height:5px;border-radius:50%;background:var(--muted-2)}
.gw-link-dot.is-on{background:var(--accent);box-shadow:0 0 8px var(--accent)}
.gw-status-row{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.gw-status-tile{display:flex;flex-direction:column;gap:3px;padding:10px 12px;border-radius:var(--radius-sm);background:var(--panel-2);border:1px solid var(--line);min-width:0}
.gw-tile-label{font-size:10px;font-weight:600;letter-spacing:.08em;color:var(--muted-2)}
.gw-tile-value{font-size:13px;font-weight:600;color:var(--text);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.gw-tile-sub{display:inline-flex;align-items:center;gap:5px;font-size:11px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.gw-service-list{display:flex;flex-direction:column;gap:8px}
.gw-service-row{display:flex;align-items:center;gap:10px;min-width:0}
.gw-service-icon{display:inline-flex;align-items:center;justify-content:center;width:30px;height:30px;border-radius:9px;background:var(--panel-2);color:var(--muted);flex-shrink:0}
.gw-service-copy{display:flex;flex-direction:column;flex:1;min-width:0}
.gw-service-copy strong{font-size:12.5px;color:var(--text)}
.gw-service-copy span{font-size:11px;color:var(--muted)}
.gw-mini-meta{display:grid;grid-template-columns:1fr 1fr;gap:10px 12px}
.gw-mini-meta > div{display:flex;flex-direction:column;gap:2px;min-width:0}
.gw-mini-meta span{font-size:10px;letter-spacing:.06em;text-transform:uppercase;color:var(--muted-2)}
.gw-mini-meta strong{font-size:12px;color:var(--text-soft);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}

/* Responsive */
@media (max-width:1320px){
  :root{--preview-w:340px}
  .content-wrap{padding:26px 24px 20px;gap:20px}
}
@media (max-width:1279px){
  .preview-col{display:none}
  .content-wrap{max-width:1100px}
}
@media (max-width:1023px){
  .sidebar{display:none}
  .mobile-bar{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:14px 18px 8px}
  .mobile-bar .brand{padding:0}
  .mobile-nav{display:flex;gap:6px;overflow-x:auto;padding:6px 14px 10px;scrollbar-width:none}
  .mobile-nav::-webkit-scrollbar{display:none}
  .mobile-nav .nav-item{padding:9px 14px;font-size:12.5px;gap:7px;white-space:nowrap;flex-shrink:0}
  .mobile-nav .nav-item svg{width:15px;height:15px}
  .content-wrap{padding:18px 18px 24px}
}
@media (max-width:860px){
  .two-col{grid-template-columns:minmax(0,1fr)}
  .form-grid.g4{grid-template-columns:repeat(2,minmax(0,1fr))}
  .form-grid.g3{grid-template-columns:repeat(2,minmax(0,1fr))}
  .stat-grid{grid-template-columns:repeat(2,minmax(0,1fr))}
  .facts,.kv-table{grid-template-columns:minmax(0,1fr)}
}
@media (max-width:620px){
  .card{padding:19px 17px;border-radius:20px}
  .page-title{font-size:30px}
  .page-lead{font-size:13.5px}
  .form-grid,.form-grid.g3,.form-grid.g4{grid-template-columns:minmax(0,1fr)}
  .hero-top{flex-direction:column;gap:8px}
  .hero-title{font-size:21px}
  .stat-grid{grid-template-columns:repeat(2,minmax(0,1fr))}
  .stat-value{font-size:23px}
  .preview-col{display:none}
  .site-footer{padding-bottom:28px}
}
@media (prefers-reduced-motion:reduce){*,*::before,*::after{animation-duration:.01ms !important;transition-duration:.01ms !important}}
</style>
</head>
<body>
<div class="app">
  <!-- ================= SIDEBAR ================= -->
  <aside class="sidebar">
    <a class="brand" href="#/overview">
      <img class="brand-logo" src="/assets/bambutagger.png" alt="BambuTagger Logo">
      <span class="brand-copy"><span class="brand-name">BambuTagger</span><span class="brand-sub">LABELBUDDY</span></span>
    </a>
    <nav class="nav" aria-label="Hauptnavigation">
      <a class="nav-item" href="#/overview" data-route="overview"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></svg><span>Übersicht</span></a>
      <a class="nav-item" href="#/ql" data-route="ql"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M20.6 13.4 13.4 20.6a2 2 0 0 1-2.8 0L3 13V3h10l7.6 7.6a2 2 0 0 1 0 2.8z"/><circle cx="7.5" cy="7.5" r="1.5"/></svg><span>QL-600</span></a>
      <a class="nav-item" href="#/printer" data-route="printer"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M6 9V3h12v6"/><rect x="3" y="9" width="18" height="8" rx="2"/><path d="M6 14h12v7H6z"/></svg><span>Bluetooth-Drucker</span></a>
      <a class="nav-item" href="#/network" data-route="network"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 8.5a16 16 0 0 1 20 0"/><path d="M5.5 12a10.5 10.5 0 0 1 13 0"/><path d="M9 15.5a5 5 0 0 1 6 0"/><circle cx="12" cy="19" r="1"/></svg><span>Netzwerk</span></a>
      <a class="nav-item" href="#/firmware" data-route="firmware"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="6" y="6" width="12" height="12" rx="2"/><rect x="9" y="9" width="6" height="6" rx="1"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/></svg><span>Firmware</span></a>
      <a class="nav-item" href="#/guide" data-route="guide"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M4 5a2 2 0 0 1 2-2h5v18H6a2 2 0 0 1-2-2z"/><path d="M20 5a2 2 0 0 0-2-2h-5v18h5a2 2 0 0 0 2-2z"/></svg><span>Anleitung</span></a>
    </nav>
    <div class="sidebar-foot">
      <div class="device-card">
        <div class="device-card-top"><span id="sideDot" class="conn-dot"></span><span id="sideTitle" class="device-card-title">Verbinde …</span></div>
        <span id="sideSub" class="device-card-sub">v– · –</span>
      </div>
      <div class="sidebar-credit">by <a href="https://www.bambutagger.de" target="_blank" rel="noopener">BambuTagger</a></div>
    </div>
  </aside>

  <div class="main-col">
    <!-- mobile header -->
    <div class="mobile-bar">
      <a class="brand" href="#/overview">
        <img class="brand-logo" src="/assets/bambutagger.png" alt="BambuTagger Logo">
        <span class="brand-copy"><span class="brand-name">BambuTagger</span><span class="brand-sub">LABELBUDDY</span></span>
      </a>
      <span id="mobileBadge" class="badge badge-muted"><span class="badge-dot"></span>–</span>
    </div>
    <nav class="mobile-nav" aria-label="Navigation">
      <a class="nav-item" href="#/overview" data-route="overview"><span>Übersicht</span></a>
      <a class="nav-item" href="#/ql" data-route="ql"><span>QL-600</span></a>
      <a class="nav-item" href="#/printer" data-route="printer"><span>Bluetooth-Drucker</span></a>
      <a class="nav-item" href="#/network" data-route="network"><span>Netzwerk</span></a>
      <a class="nav-item" href="#/firmware" data-route="firmware"><span>Firmware</span></a>
      <a class="nav-item" href="#/guide" data-route="guide"><span>Anleitung</span></a>
    </nav>

    <div class="content-wrap">
      <main class="content">
        <div id="apBanner" class="banner hidden">
          <span class="dot"></span>
          <span><b>Einrichtungsmodus:</b> Der <span class="js-board-short">Atom Lite</span> stellt den Access Point <b id="apSsidTxt">BambuTagger-LabelBuddy</b> bereit
          (Passwort <b id="apPassTxt">987654321</b>, Seite <b>http://192.168.4.1/</b>). WLAN-Daten eingeben und speichern –
          danach verbindet sich das Gerät mit deinem Heim-/Werkstatt-WLAN.</span>
        </div>

        <div id="cfgForm">
          <!-- ================= ÜBERSICHT ================= -->
          <section class="page" id="page-overview">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow" id="heroEyebrow">Übersicht · QL-600-Emulation</div>
                <h1 class="page-title">Ein Proxy. <span class="accent" id="heroTitleTarget">Aus Bluetooth Label Printer wird QL-600.</span></h1>
                <p class="page-lead" id="heroLead">Der <span class="js-board">M5Stack Atom Lite</span> nimmt Brother-QL-600-Druckdaten über WLAN auf Port 9100 entgegen,
                  wandelt jede Seite in ein 203-dpi-Bitmap um und sendet sie per Bluetooth an deinen Etikettendrucker.</p>
              </div>
            </header>

            <div class="card hero-card">
              <div class="hero-top">
                <div>
                  <div class="eyebrow">Bridge</div>
                  <div class="hero-title">BambuTagger-LabelBuddy</div>
                  <div class="hero-meta" id="heroMeta">v– · –</div>
                </div>
                <span id="heroBadge" class="badge badge-muted"><span class="badge-dot"></span>–</span>
              </div>
              <div id="heroNotice" class="notice">
                <span class="ico"><svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12l5 5L20 7"/></svg></span>
                <div><strong id="heroNoticeTitle">Verbinde …</strong><span id="heroNoticeText">Status wird geladen.</span></div>
              </div>
              <div class="facts">
                <div class="fact"><span class="k">QL-Client</span><span class="v" id="heroClient">–</span></div>
                <div class="fact"><span class="k" id="heroLinkLabel">CT221B (BLE)</span><span class="v"><span id="heroBle" class="state">–</span></span></div>
                <div class="fact"><span class="k">Virtuelles Band</span><span class="v" id="heroTape">–</span></div>
                <div class="fact"><span class="k" id="heroTargetLabel">CT221B-Ziel</span><span class="v" id="heroTarget">–</span></div>
              </div>
              <div class="hero-actions">
                <button type="button" id="btnTest" class="btn btn-primary"><svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M6 9V3h12v6"/><rect x="3" y="9" width="18" height="8" rx="2"/><path d="M6 14h12v7H6z"/></svg><span id="btnTestLabel">Testetikett senden</span></button>
                <a class="btn btn-outline" href="#/firmware">Firmware prüfen</a>
                <span id="statTestMsg" class="test-msg"></span>
              </div>
            </div>

            <div class="stat-grid">
              <div class="stat-tile"><div class="stat-label">Aufträge</div><div class="stat-value" id="statJobs">0</div><div class="stat-sub">Von QL-Clients</div></div>
              <div class="stat-tile"><div class="stat-label">Etiketten</div><div class="stat-value" id="statPages">0</div><div class="stat-sub" id="statPagesSub">An CT221B gedruckt</div></div>
              <div class="stat-tile"><div class="stat-label">Fehler</div><div class="stat-value" id="statErrors">0</div><div class="stat-sub">Seit dem Start</div></div>
              <div class="stat-tile"><div class="stat-label">Laufzeit</div><div class="stat-value neutral" id="statUptime">–</div><div class="stat-sub">Seit letztem Start</div></div>
            </div>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">QL-600-Emulation</div><div class="card-title">Brother-Drucker im Netzwerk</div>
                  <div class="card-sub">In BambuTagger/Bambuddy als <b>Brother QL (Netzwerk)</b> mit Modell <b>QL-600</b> einrichten. Die Adresse entspricht dem unten angezeigten Host und Port 9100.</div></div>
                <span class="card-action badge badge-neutral">TCP 9100</span>
              </div>
              <div class="copy-row" style="margin-bottom:14px">
                <span id="statAddress" class="addr">–</span>
                <button type="button" id="btnCopy" class="btn btn-outline btn-sm">Adresse kopieren</button>
              </div>
              <div class="kv-table">
                <div class="kv-row"><span class="k">QL-Client</span><span class="v" id="statClient">–</span></div>
                <div class="kv-row"><span class="k">Virtuelles Band</span><span class="v"><span id="statTape" class="mono">–</span> <span id="statTapeLabel" class="muted"></span></span></div>
                <div class="kv-row"><span class="k">Letzter Druck</span><span class="v" id="statLast">–</span></div>
                <div class="kv-row"><span class="k">Letzte Umwandlung</span><span class="v" id="statLastPage">–</span></div>
                <div class="kv-row full"><span class="k">Letzte Meldung</span><span class="v" id="statLastError">–</span></div>
              </div>
            </div>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">Protokoll</div><div class="card-title">Live-Protokoll</div>
                  <div class="card-sub">Statusabfragen, Druckaufträge, Umwandlungswerte und Fehler des <span class="js-board-short">Atom Lite</span>.</div></div>
                <div class="card-action"><button type="button" id="btnLogRefresh" class="btn btn-outline btn-sm">Aktualisieren</button></div>
              </div>
              <pre id="log" class="log-view">Lade Protokoll …</pre>
            </div>
          </section>

          <!-- ================= DRUCKER ================= -->
          <section class="page hidden" id="page-ql">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow">QL-600 · Emulation</div>
                <h1 class="page-title">QL-600 im <span class="accent">Netzwerk.</span></h1>
                <p class="page-lead">Der <span class="js-board-short">Atom Lite</span> meldet sich bei BambuTagger/Bambuddy als Brother QL-600. Lege hier fest, welches virtuelle Band an die Software gemeldet wird.</p>
              </div>
            </header>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">Brother QL-600</div><div class="card-title">Virtuelles Band</div>
                  <div class="card-sub">Dieses Medium meldet der Proxy an BambuTagger/Bambuddy. Es muss mit „Loaded tape“ in der Software übereinstimmen.</div></div>
                <span class="card-action badge badge-neutral">QL-600</span>
              </div>
              <div class="field" style="max-width:520px">
                <label class="field-label" for="qlTape">Virtuelles Band / Medium</label>
                <select id="qlTape" class="input">
                  <option value="50">50 mm Endlosband (DK-22223) – empfohlen</option>
                  <option value="54">54 mm Endlosband</option>
                  <option value="38">38 mm Endlosband</option>
                  <option value="29">29 mm Endlosband</option>
                  <option value="12">12 mm Endlosband</option>
                  <option value="62">62 mm Endlosband</option>
                  <option value="62x29">62 × 29 mm Etiketten (DK-11209)</option>
                  <option value="29x90">29 × 90 mm Etiketten (DK-11201)</option>
                </select>
                <p class="field-hint" id="qlHint">Die QL-Daten werden anschließend auf das Etikett des Bluetooth-Druckers eingepasst (max. 48 mm Druckbreite, kein Hochskalieren im proportionalen Modus).</p>
              </div>
              <div class="chips">
                <span class="chip">Druckeradresse: <span id="printerAddr" class="mono">–</span></span>
                <span class="chip">Aufträge: <span id="printerJobs">0</span></span>
                <span class="chip">Etiketten: <span id="printerPages">0</span></span>
              </div>
            </div>

            <div class="card">
              <div class="savebar">
                <button type="button" class="btn btn-primary js-save">Speichern &amp; neu starten</button>
                <span class="msg js-save-msg">Änderungen am virtuellen QL-600-Band werden nach einem Neustart aktiv.</span>
              </div>
            </div>
          </section>

          <section class="page hidden" id="page-printer">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow">Bluetooth-Drucker · Zielgerät &amp; Einpassung</div>
                <h1 class="page-title">Bluetooth-Drucker <span class="accent">einrichten.</span></h1>
                <p class="page-lead">Wähle Zielgerät, Zielmedium und Verbindung – CT221B per Bluetooth LE oder Bixolon SPP-R200II per Bluetooth Classic.</p>
              </div>
            </header>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">Zielgerät</div><div class="card-title">Drucker auswählen</div>
                  <div class="card-sub" id="targetSupportSub">Der M5Stack Atom Lite unterstützt entweder den Clabel CT221B (Bluetooth LE, TSPL) oder den Bixolon SPP-R200II (Bluetooth Classic, ESC/POS).</div></div>
                <span class="card-action badge badge-neutral">Bluetooth</span>
              </div>
              <div class="field" style="max-width:520px">
                <label class="field-label" for="printerType">Zielgerät</label>
                <select id="printerType" class="input">
                  <option value="0">Clabel CT221B – Bluetooth LE / TSPL</option>
                  <option value="1" id="printerTypeBixolonOption">Bixolon SPP-R200II – Bluetooth Classic SPP / ESC/POS</option>
                </select>
                <p class="field-hint" id="targetHint">NimBLE (CT221B) und Bluetooth Classic (Bixolon) können auf dem ESP32 nicht gleichzeitig laufen. Nach dem Umschalten startet das Gerät neu und initialisiert nur den gewählten Funkstack.</p>
              </div>
            </div>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow" id="mediaCardEyebrow">CT221B</div><div class="card-title" id="mediaCardTitle">Zielmedium &amp; Einpassung</div>
                  <div class="card-sub" id="mediaCardSub">Rollenbreite, Druckbreite, Etikettenhöhe und Ausrichtung bestimmen, wie das Bitmap an den CT221B gesendet wird.</div></div>
                <span id="mediaBadge" class="card-action badge badge-accent"><span class="badge-dot"></span>TSPL 203 dpi</span>
              </div>
              <div class="form-grid g3">
                <div class="field"><label class="field-label" for="rollWidthMm">Rollenbreite (mm)</label><input class="input" type="number" id="rollWidthMm" min="25" max="58" step="1"></div>
                <div class="field"><label class="field-label" for="printWidthMm">Druckbreite (mm)</label><input class="input" type="number" id="printWidthMm" min="25" max="48" step="1"></div>
                <div class="field"><label class="field-label" for="labelHeightMm">Etikettenhöhe (mm)</label><input class="input" type="number" id="labelHeightMm" min="10" max="250" step="1"></div>
              </div>
              <div class="form-grid g4">
                <div class="field js-ct-only"><label class="field-label" for="gapMm">Lücke (mm)</label><input class="input" type="number" id="gapMm" min="0" max="10" step="1"></div>
                <div class="field"><label class="field-label" for="mediaMode">Medienart</label><select class="input" id="mediaMode"><option value="0">Gap-Etiketten (Label-Modus)</option><option value="1">Schwarzmarken (Label-Modus)</option><option value="2">Endlos / Quittung (Receipt-Modus)</option></select></div>
                <div class="field js-ct-only"><label class="field-label" for="density">Dichte (0–15)</label><input class="input" type="number" id="density" min="0" max="15" step="1"></div>
                <div class="field js-ct-only"><label class="field-label" for="speed">Tempo (1–12)</label><input class="input" type="number" id="speed" min="1" max="12" step="1"></div>
              </div>
              <div class="form-grid g3">
                <div class="field"><label class="field-label" for="orientation">Ausrichtung (QL → Etikett)</label>
                  <select class="input" id="orientation">
                    <option value="0">Automatisch (BambuTagger/Bambuddy)</option>
                    <option value="1">0° – unverändert wie QL-Raster</option>
                    <option value="2">90° rechts (im Uhrzeigersinn)</option>
                    <option value="3">90° links (gegen Uhrzeigersinn)</option>
                  </select></div>
                <div class="field"><label class="field-label" for="fitMode">Einpassung</label>
                  <select class="input" id="fitMode">
                    <option value="0">Proportional (Seitenverhältnis)</option>
                    <option value="1">Etikett füllen (Breite + Höhe)</option>
                  </select></div>
                <div class="field"><label class="field-label" for="marginMm">Sicherheitsrand (mm)</label><input class="input" type="number" id="marginMm" min="0" max="5" step="1"></div>
              </div>
              <div class="hint-box"><b>Ausrichtung:</b> BambuTagger/Bambuddy dreht Etiketten, die längs zum Band laufen, um 90° nach links.
                „Automatisch“ dreht solche Seiten zurück; bei einem 90° nach links gedrehten Druck <b>90° rechts</b> wählen.
                <b>Einpassung:</b> „Proportional“ erhält das Seitenverhältnis, „Etikett füllen“ nutzt die volle nutzbare Breite und Höhe
                (bei nahezu quadratischen Motiven bewusst gestreckt). Der <b>Sicherheitsrand</b> bleibt an allen Seiten frei.</div>
              <label class="check js-ct-only"><input type="checkbox" id="sendMediaSetup"><span>Medien-Setup (<code>SIZE / GAP</code>) mitsenden
                <small>Wie in der Clabel-App. Bei Vorschub- oder Stauproblemen ausschalten: dann nutzt der CT221B seine zuletzt kalibrierte Etikettenlänge (Doppelklick auf die Powertaste kalibriert neu).</small></span></label>
            </div>

            <div class="card js-ct-only" id="ctBluetoothCard">
              <div class="card-head">
                <div><div class="eyebrow">Bluetooth LE</div><div class="card-title">CT221B-Verbindung</div>
                  <div class="card-sub">Der <span class="js-board-short">Atom Lite</span> sucht nach einem Gerät, dessen Name den Filter enthält (oder das den Clabel-BLE-Service ausstrahlt).</div></div>
                <span id="bleCardBadge" class="card-action badge badge-muted"><span class="badge-dot"></span>–</span>
              </div>
              <div class="kv-table" style="margin-bottom:16px">
                <div class="kv-row"><span class="k">Status</span><span class="v"><span id="statBleState" class="state">–</span></span></div>
                <div class="kv-row"><span class="k">Gerät</span><span class="v mono" id="statBleName">–</span></div>
                <div class="kv-row"><span class="k">BLE-Adresse</span><span class="v mono" id="statBleAddr">–</span></div>
                <div class="kv-row"><span class="k">Signal / MTU</span><span class="v" id="statBleRadio">–</span></div>
                <div class="kv-row"><span class="k">Akku</span><span class="v" id="statBleBattery">–</span></div>
                <div class="kv-row"><span class="k">Etikettenstatus</span><span class="v"><span id="statPrinter" class="state">–</span></span></div>
              </div>
              <div class="form-grid">
                <div class="field"><label class="field-label" for="btName">Geräte-Namensfilter</label><input class="input" type="text" id="btName" maxlength="23" placeholder="CT221B"></div>
                <div class="field"><label class="field-label" for="btAddr">BLE-Adresse (optional)</label><input class="input mono" type="text" id="btAddr" maxlength="17" placeholder="automatisch"></div>
              </div>
              <div class="btnrow">
                <button type="button" id="btnReconnect" class="btn btn-outline btn-sm">Verbindung neu aufbauen</button>
                <button type="button" id="btnForget" class="btn btn-danger-ghost btn-sm">BLE-Adresse vergessen</button>
              </div>
            </div>

            <div class="card js-bixolon-only hidden" id="bixolonCard">
              <div class="card-head">
                <div><div class="eyebrow">Bluetooth Classic · SPP</div><div class="card-title">Bixolon SPP-R200II</div>
                  <div class="card-sub">Der Atom Lite verbindet sich als SPP-Master mit dem Drucker. Die Bluetooth-Adresse findest du im Selbsttest des Druckers oder über die Gerätesuche.</div></div>
                <span id="bixCardBadge" class="card-action badge badge-muted"><span class="badge-dot"></span>–</span>
              </div>
              <div class="kv-table" style="margin-bottom:16px">
                <div class="kv-row"><span class="k">Status</span><span class="v"><span id="bixStatState" class="state">–</span></span></div>
                <div class="kv-row"><span class="k">Gerät</span><span class="v mono" id="bixStatName">–</span></div>
                <div class="kv-row"><span class="k">Adresse</span><span class="v mono" id="bixStatAddr">–</span></div>
                <div class="kv-row"><span class="k">Modus</span><span class="v" id="bixStatMode">–</span></div>
              </div>
              <div class="form-grid">
                <div class="field"><label class="field-label" for="bixolonAddr">Bluetooth-Adresse</label><input class="input mono" type="text" id="bixolonAddr" maxlength="17" placeholder="aa:bb:cc:dd:ee:ff"></div>
                <div class="field"><label class="field-label" for="bixolonPin">Pairing-PIN</label><input class="input" type="text" id="bixolonPin" maxlength="16" placeholder="0000"></div>
                <div class="field"><label class="field-label" for="bixolonChannel">SPP-Kanal (0 = automatisch)</label><input class="input" type="number" id="bixolonChannel" min="0" max="30" step="1"></div>
                <div class="field"><label class="field-label" for="bixolonFeedMm">Vorschub nach Druck (mm)</label><input class="input" type="number" id="bixolonFeedMm" min="0" max="31" step="1"></div>
              </div>
              <div class="btnrow">
                <button type="button" id="btnBtScan" class="btn btn-outline btn-sm">Bluetooth-Geräte suchen</button>
                <button type="button" id="btnBixReconnect" class="btn btn-outline btn-sm">Verbindung neu aufbauen</button>
                <button type="button" id="btnBixCalibrate" class="btn btn-outline btn-sm">Label kalibrieren</button>
                <span id="bixCalMsg" class="test-msg"></span>
              </div>
              <div id="btScanResults" class="chips" style="margin-top:12px"></div>
              <div class="hint-box" style="margin-top:12px"><b>Medien:</b> Bei <b>Gap-Etiketten</b> oder <b>Schwarzmarken</b> arbeitet der SPP-R200II im Label-Modus (nach dem ersten Umschalten einmal kalibrieren – der Drucker zieht dabei 3 Etiketten ein). Bei <b>Endlos / Quittung</b> im Receipt-Modus wird das Bild als Rasterbon gedruckt und danach um die eingestellten Millimeter (Standard 3 mm) vorgeschoben. Der virtuelle QL-Bandwert bleibt davon unabhängig.</div>
            </div>

            <div class="card">
              <div class="savebar">
                <button type="button" class="btn btn-primary js-save">Speichern &amp; neu starten</button>
                <span class="msg js-save-msg">Änderungen an Zielgerät, Band, Etikett, Ausrichtung und Bluetooth werden nach einem Neustart aktiv.</span>
              </div>
            </div>
          </section>

          <!-- ================= NETZWERK ================= -->
          <section class="page hidden" id="page-network">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow">Netzwerk · WLAN &amp; Hostname</div>
                <h1 class="page-title">Verbunden. <span class="accent">Und immer erreichbar.</span></h1>
                <p class="page-lead">Der <span class="js-board-short">Atom Lite</span> verbindet sich mit deinem 2,4-GHz-WLAN und bleibt über den eigenen Hotspot
                  erreichbar, falls kein Heimnetz konfiguriert oder erreichbar ist.</p>
              </div>
            </header>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">Aktueller Status</div><div class="card-title" id="netSsid">–</div></div>
                <span id="netBadge" class="card-action badge badge-muted"><span class="badge-dot"></span>–</span>
              </div>
              <div class="kv-table">
                <div class="kv-row"><span class="k">WLAN</span><span class="v" id="netSsidRow">–</span></div>
                <div class="kv-row"><span class="k">IP-Adresse</span><span class="v mono" id="statNetIp">–</span></div>
                <div class="kv-row"><span class="k">Signal</span><span class="v" id="statNetRssi">–</span></div>
                <div class="kv-row"><span class="k">Hostname</span><span class="v mono" id="statHost">–</span></div>
                <div class="kv-row"><span class="k">Hotspot</span><span class="v" id="statNetAp">–</span></div>
                <div class="kv-row"><span class="k">Hostname (DHCP)</span><span class="v mono" id="statNetMdns">–</span></div>
              </div>
            </div>

            <div class="card">
              <div class="card-head">
                <div><div class="eyebrow">WLAN wechseln</div><div class="card-title">Heimnetzwerk</div>
                  <div class="card-sub">Wähle das 2,4-GHz-Netzwerk, in dem auch BambuTagger/Bambuddy und der <span class="js-board-short">Atom Lite</span> erreichbar sind.</div></div>
                <div class="card-action"><button type="button" id="btnScan" class="btn btn-outline btn-sm">Netzwerke scannen</button></div>
              </div>
              <div class="field">
                <label class="field-label" for="wifiSsid">Netzwerkname (SSID)</label>
                <input class="input" type="text" id="wifiSsid" maxlength="32" placeholder="z. B. Werkstatt" list="wifiNets">
                <datalist id="wifiNets"></datalist>
                <p class="field-hint" id="scanHint">2,4 GHz WLAN – der ESP32 unterstützt kein 5-GHz-Band.</p>
              </div>
              <div class="form-grid">
                <div class="field"><label class="field-label" for="wifiPass">WLAN-Passwort</label><input class="input" type="password" id="wifiPass" maxlength="64" placeholder="unverändert lassen" autocomplete="new-password">
                  <p class="field-hint">Leer lassen, um das gespeicherte Passwort zu behalten.</p></div>
                <div class="field"><label class="field-label" for="hostname">Hostname (DHCP/mDNS)</label><input class="input" type="text" id="hostname" maxlength="31" placeholder="bambutagger-labelbuddy">
                  <p class="field-hint" id="hostnameHint">Erreichbar als <code>hostname.local</code> (Kleinbuchstaben, Ziffern, Bindestrich).</p></div>
              </div>
              <label class="check"><input type="checkbox" id="openNet"><span>Offenes WLAN (kein Passwort)<small>Nur aktivieren, wenn das Netzwerk tatsächlich ohne Passwort betrieben wird.</small></span></label>
              <div class="savebar" style="margin-top:18px">
                <button type="button" class="btn btn-primary js-save">Speichern &amp; neu starten</button>
                <span class="msg js-save-msg">Die Änderung wird nach einem Neustart des <span class="js-board-short">Atom Lite</span> aktiv.</span>
              </div>
            </div>
          </section>

          <!-- ================= FIRMWARE ================= -->
          <section class="page hidden" id="page-firmware">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow">Firmware · GitHub-OTA &amp; Diagnose</div>
                <h1 class="page-title">Aktuell bleiben. <span class="accent">Ohne USB-Kabel.</span></h1>
                <p class="page-lead">Aktualisiere die Firmware direkt aus dem neuesten GitHub-Release. Prüfe Speicher und
                  Laufzeit oder starte den <span class="js-board-short">Atom Lite</span> neu.</p>
              </div>
            </header>

            <div class="two-col">
              <div class="card">
                <div class="card-head">
                  <div><div class="eyebrow">System</div><div class="card-title">Gerät &amp; Version</div></div>
                  <span class="card-action badge badge-accent"><span class="badge-dot"></span><span id="fwBadge">–</span></span>
                </div>
                <div class="kv-table" style="grid-template-columns:minmax(0,1fr)">
                  <div class="kv-row"><span class="k">Firmware</span><span class="v">BambuTagger-LabelBuddy <span id="statFw">–</span></span></div>
                  <div class="kv-row"><span class="k">Chip</span><span class="v" id="fwChip">–</span></div>
                  <div class="kv-row"><span class="k">CPU</span><span class="v" id="fwCpu">–</span></div>
                  <div class="kv-row"><span class="k">Hostname</span><span class="v mono" id="fwHost">–</span></div>
                  <div class="kv-row"><span class="k">Laufzeit</span><span class="v" id="fwUptime">–</span></div>
                  <div class="kv-row"><span class="k">MAC-Adresse</span><span class="v mono" id="fwMac">–</span></div>
                </div>
              </div>
              <div class="card">
                <div class="card-head">
                  <div><div class="eyebrow">Ressourcen</div><div class="card-title">Speicher</div></div>
                </div>
                <div class="res-row">
                  <div class="res-head"><strong>Interner RAM</strong><span id="ramText">–</span></div>
                  <div class="progress"><div class="progress-fill" id="ramBar"></div></div>
                </div>
                <div class="res-row">
                  <div class="res-head"><strong>App-Partition</strong><span id="flashText">–</span></div>
                  <div class="progress"><div class="progress-fill" id="flashBar"></div></div>
                </div>
                <p class="hint-box" style="margin-top:16px">Der Partitionstisch bietet zwei 2,03-MB-App-Slots für OTA-Updates.
                  Während eines Updates wird der inaktive Slot beschrieben; die aktive Firmware bleibt bis zum Neustart unverändert.</p>
              </div>
            </div>

            <div class="card ota-card">
              <div class="card-head">
                <div><div class="eyebrow">GitHub-Release</div><div class="card-title">Ein-Klick-Update</div>
                  <div class="card-sub">Prüft das neueste Release auf GitHub und installiert die Firmware direkt auf dem <span class="js-board-short">Atom Lite</span>.
                    Nur mit verbundenem WLAN (Internetzugang) möglich.</div></div>
                <div class="card-action"><button type="button" id="btnOtaCheck" class="btn btn-outline btn-sm">Erneut prüfen</button></div>
              </div>
              <div class="ota-versions">
                <div class="ota-ver"><span>Installiert</span><strong id="otaCurrent">–</strong></div>
                <div class="ota-ver"><span>Neuestes Release</span><strong id="otaLatest">–</strong></div>
                <div class="ota-ver"><span>Status</span><strong><span id="otaStatus" class="state">Noch nicht geprüft.</span></strong></div>
              </div>
              <div class="ota-status-row">
                <span id="otaBadge" class="badge badge-muted"><span class="badge-dot"></span>–</span>
                <a id="otaReleaseLink" class="hidden" target="_blank" rel="noopener" style="color:var(--accent);font-size:12.5px;font-weight:500">Release auf GitHub öffnen ↗</a>
              </div>
              <div class="progress" id="otaProgressWrap" style="display:none"><div class="progress-fill" id="otaBar"></div></div>
              <div class="ota-actions">
                <button type="button" id="btnOtaUpdate" class="btn btn-primary" disabled>Update installieren</button>
                <span class="small muted">SHA-256-Prüfung gegen <code class="js-ota-manifest">firmware.json</code> · Neustart nach erfolgreicher Installation</span>
              </div>
              <div class="ota-note">
                <svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6z"/><path d="M9 12l2 2 4-4"/></svg>
                <span>Das Update wird von <code>github.com/VID-PRO/BambuTagger-LabelBuddy</code> geladen, gegen die Prüfsumme in <code class="js-ota-manifest">firmware.json</code>
                  geprüft und in den freien OTA-Slot geschrieben. Bei einem Fehler bleibt die bisherige Firmware aktiv. Währenddessen ist der Druck pausiert.</span>
              </div>
            </div>

            <div class="card">
              <div class="card-head" style="margin-bottom:0;align-items:center">
                <div><div class="eyebrow">Neustart</div><div class="card-title" style="font-size:16px"><span class="js-board-short">Atom Lite</span> neu starten</div>
                  <div class="card-sub">Beendet laufende Verbindungen und startet die Firmware neu. Die gespeicherte Konfiguration bleibt erhalten.</div></div>
                <div class="card-action"><button type="button" id="btnReboot" class="btn btn-ghost btn-sm">Jetzt neu starten</button></div>
              </div>
            </div>
          </section>

          <!-- ================= ANLEITUNG ================= -->
          <section class="page hidden" id="page-guide">
            <header class="page-header">
              <div class="page-header-copy">
                <div class="eyebrow">Anleitung · Inbetriebnahme</div>
                <h1 class="page-title">In drei Schritten <span class="accent">zum ersten Etikett.</span></h1>
                <p class="page-lead">BambuTagger/Bambuddy als Brother QL-600 einrichten, Band und Etikett angleichen – und
                  schon landen Spool-Labels auf deinem Etikettendrucker.</p>
              </div>
            </header>

            <div class="two-col">
              <div class="card">
                <div class="eyebrow">BambuTagger / Bambuddy</div>
                <div class="card-title">QL-600 einrichten</div>
                <div class="guide-list">
                  <div class="guide-step"><span class="step-num">1</span><div><strong>Labelprinter öffnen</strong><span>Einstellungen → Filament → Label printer. Als Typ <b>Brother QL (Netzwerk)</b> wählen.</span></div></div>
                  <div class="guide-step"><span class="step-num">2</span><div><strong>Adresse eintragen</strong><span><code>bambutagger-labelbuddy.local:9100</code> oder die IP-Adresse des <span class="js-board-short">Atom Lite</span> mit Port <code>9100</code>.</span></div></div>
                  <div class="guide-step"><span class="step-num">3</span><div><strong>Modell &amp; Band wählen</strong><span>Modell <b>QL-600</b>. „Loaded tape“ muss exakt dem virtuellen Band auf der Seite <a href="#/ql" style="color:var(--accent)">QL-600</a> entsprechen.</span></div></div>
                  <div class="guide-step"><span class="step-num">4</span><div><strong>Testdruck</strong><span>In BambuTagger/Bambuddy „Test print“ auslösen oder auf der <a href="#/overview" style="color:var(--accent)">Übersicht</a> ein Testetikett senden.</span></div></div>
                </div>
              </div>

              <div class="card">
                <div class="eyebrow">Band &amp; Etikett</div>
                <div class="card-title">Was passt zusammen?</div>
                <div class="table-wrap">
                  <table class="tbl">
                    <thead><tr><th>Virtuelles Band</th><th>BambuTagger „Loaded tape“</th><th>Ergebnis auf dem Etikett</th></tr></thead>
                    <tbody>
                      <tr><td>50 mm Endlos</td><td>50 mm continuous</td><td>Empfohlen; bei 30 mm Etikettenlänge fast 48 × 30 mm</td></tr>
                      <tr><td>38 mm Endlos</td><td>38 mm continuous</td><td>Mit 90° rechts und Proportional ca. 29 × 30 mm</td></tr>
                      <tr><td>62 × 29 mm</td><td>62 × 29 mm die-cut (DK-11209)</td><td>Wird auf ca. 48 × 18,7 mm verkleinert und zentriert</td></tr>
                      <tr><td>62 mm Endlos</td><td>62 mm continuous</td><td>Auf 48 mm Druckbreite verkleinert</td></tr>
                    </tbody>
                  </table>
                </div>
                <p class="hint-box">Meldung „The printer has … tape loaded“? Virtuelles Band auf der Seite <a href="#/ql" style="color:var(--accent)">QL-600</a>
                  und „Loaded tape“ in BambuTagger/Bambuddy auf denselben Wert stellen.</p>
              </div>
            </div>

            <div class="two-col">
              <div class="card">
                <div class="eyebrow">Tipps</div>
                <div class="card-title">Ausrichtung &amp; Einpassung</div>
                <div class="guide-list">
                  <div class="guide-step"><span class="step-num"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12a9 9 0 1 1-2.64-6.36"/><path d="M21 3v6h-6"/></svg></span><div><strong>90° nach links gedreht?</strong><span>Unter Bluetooth-Drucker → Ausrichtung <b>90° rechts</b> wählen. „Automatisch“ dreht Seiten zurück, wenn die Rasterzeilenzahl ≥ druckbare Bandpunkte ist.</span></div></div>
                  <div class="guide-step"><span class="step-num"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7h11l-3-3M17 17H6l3 3"/></svg></span><div><strong>Motiv zu schmal?</strong><span>„Etikett füllen“ nutzt die volle nutzbare Breite und Höhe (Streckung). „Proportional“ erhält das Seitenverhältnis und wirkt meist natürlicher.</span></div></div>
                  <div class="guide-step"><span class="step-num"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M4 8V6a2 2 0 0 1 2-2h2M16 4h2a2 2 0 0 1 2 2v2M20 16v2a2 2 0 0 1-2 2h-2M8 20H6a2 2 0 0 1-2-2v-2"/><rect x="9" y="9" width="6" height="6" rx="1"/></svg></span><div><strong>Ragt unten etwas heraus?</strong><span>Sicherheitsrand auf 1–2 mm erhöhen; bei Stau oder Vorschubproblemen das Medien-Setup (<code>SIZE/GAP</code>) ausschalten und den CT221B per Doppelklick auf die Powertaste neu kalibrieren.</span></div></div>
                </div>
              </div>
              <div class="card">
                <div class="eyebrow">Steuerung</div>
                <div class="card-title">LED &amp; Taste am <span class="js-board-short">Atom Lite</span></div>
                <div class="table-wrap">
                  <table class="tbl">
                    <thead><tr><th>LED</th><th>Bedeutung</th></tr></thead>
                    <tbody>
                      <tr><td>Blau/Violett pulsierend</td><td>Einrichtungsmodus (Access Point)</td></tr>
                      <tr><td>Gelb blinkend</td><td>Suche nach Drucker / Bluetooth-Verbindungsaufbau</td></tr>
                      <tr><td>Grün atmend</td><td>Verbunden und druckbereit</td></tr>
                      <tr><td>Orange / Rot blinkend</td><td>Etikettenfehler (CT221B) / Bluetooth-Fehler</td></tr>
                      <tr><td>Cyan / Magenta blinkend</td><td>Druckauftrag / Testdruck</td></tr>
                    </tbody>
                  </table>
                </div>
                <p class="hint-box"><b>Taste kurz:</b> BLE-Verbindung neu aufbauen. <b>5 Sekunden halten:</b> Werkseinstellungen
                  (WLAN, BLE-Adresse, Druckparameter) löschen und neu starten.</p>
              </div>
            </div>
          </section>
        </div>
      </main>

      <!-- ================= LIVE STATUS RAIL ================= -->
      <aside class="preview-col" aria-label="Live-Status">
        <div class="preview-sticky">
          <div class="preview-card card">
            <header class="preview-head">
              <div><div class="preview-kicker">Live-Status</div><div class="preview-title">Drucker-Status</div></div>
              <span id="railBadge" class="badge badge-muted"><span class="badge-dot"></span>–</span>
            </header>
            <div class="gw-flow">
              <div class="gw-node is-on" id="railNodeClient">
                <span class="gw-node-icon"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M6 9V3h12v6"/><rect x="3" y="9" width="18" height="8" rx="2"/><path d="M6 14h12v7H6z"/></svg></span>
                <span class="gw-node-copy"><strong>QL-Client</strong><span id="railClientSub">BambuTagger · Port 9100</span></span>
              </div>
              <div class="gw-link-line" aria-hidden="true"><span id="railLinkDot1" class="gw-link-dot is-on"></span><svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7h11l-3-3M17 17H6l3 3"/></svg><span id="railLinkDot2" class="gw-link-dot is-on"></span></div>
              <div class="gw-node is-on" id="railNodeBridge">
                <span class="gw-node-icon"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="7" rx="2"/><rect x="3" y="13" width="18" height="7" rx="2"/><path d="M7 7.5h.01M7 16.5h.01"/></svg></span>
                <span class="gw-node-copy"><strong class="js-board-short">Atom Lite</strong><span id="railBridgeSub">–</span></span>
              </div>
              <div class="gw-link-line" aria-hidden="true"><span id="railLinkDot3" class="gw-link-dot"></span><svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7h11l-3-3M17 17H6l3 3"/></svg><span id="railLinkDot4" class="gw-link-dot"></span></div>
              <div class="gw-node" id="railNodePrinter">
                <span class="gw-node-icon"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7l10 10-5 4V3l5 4L7 17"/></svg></span>
                <span class="gw-node-copy"><strong id="railPrinterName">CT221B</strong><span id="railPrinterSub">–</span></span>
              </div>
            </div>
            <div class="gw-status-row">
              <div class="gw-status-tile"><span class="gw-tile-label">WLAN</span><strong class="gw-tile-value" id="railWifiVal">–</strong><span class="gw-tile-sub" id="railWifiSub">–</span></div>
              <div class="gw-status-tile"><span class="gw-tile-label">QL-BAND</span><strong class="gw-tile-value" id="railQlVal">–</strong><span class="gw-tile-sub" id="railQlSub">–</span></div>
            </div>
            <div class="preview-divider"></div>
            <div class="gw-service-list">
              <div class="gw-service-row">
                <span class="gw-service-icon"><svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M4 7h16M4 12h16M4 17h10"/></svg></span>
                <span class="gw-service-copy"><strong>QL-600-Emulation</strong><span>TCP-Port 9100</span></span>
                <span id="railClientBadge" class="badge badge-neutral">0 / 1</span>
              </div>
              <div class="gw-service-row">
                <span class="gw-service-icon"><svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7l10 10-5 4V3l5 4L7 17"/></svg></span>
                <span class="gw-service-copy"><strong id="railServiceName">CT221B</strong><span id="railBleSub">Bluetooth LE</span></span>
                <span id="railBleBadge" class="badge badge-neutral">–</span>
              </div>
              <div class="gw-service-row">
                <span class="gw-service-icon"><svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3v12M7 10l5 5 5-5M5 21h14"/></svg></span>
                <span class="gw-service-copy"><strong>GitHub-OTA</strong><span>Firmware-Update</span></span>
                <span id="railOtaBadge" class="badge badge-neutral">–</span>
              </div>
            </div>
            <div class="preview-divider"></div>
            <div class="gw-mini-meta">
              <div><span>Adresse</span><strong class="mono" id="railAddr">–</strong></div>
              <div><span>Hostname</span><strong class="mono" id="railHost">–</strong></div>
              <div><span>Firmware</span><strong id="railFw">–</strong></div>
              <div><span>Laufzeit</span><strong id="railUptime">–</strong></div>
              <div><span>Virtuelles Band</span><strong id="railTape">–</strong></div>
              <div><span>Letzter Druck</span><strong id="railLast">–</strong></div>
            </div>
            <p class="preview-note">Spiegelt den Zustand des <span class="js-board">M5Stack Atom Lite</span> in Echtzeit. Firmware <span id="footFw">–</span>.</p>
          </div>
        </div>
      </aside>
    </div>

    <footer class="site-footer">
      <span>Port 9100 und diese Weboberfläche haben keine Zugriffsbeschränkung – nur in einem vertrauenswürdigen LAN betreiben.</span>
      <span class="footer-sep">·</span>
      <span>Kein offizielles Produkt von Brother, Clabel oder M5Stack.</span>
      <span class="footer-sep">·</span>
      <span>© <a href="https://www.bambutagger.de" target="_blank" rel="noopener">BambuTagger</a> · AGPL-3.0 · <a href="https://github.com/VID-PRO/BambuTagger-LabelBuddy" target="_blank" rel="noopener">Quellcode</a></span>
    </footer>
  </div>
</div>

<script>
(function(){
  var cfgLoaded=false, saving=false, rebooting=false, lastStatus=null;
  var boardFull='M5Stack Atom Lite', boardShort='Atom Lite', classicBt=true;
  var otaWatch=false, otaSawBusy=false, otaReloading=false;
  var ROUTES=['overview','ql','printer','network','firmware','guide'];
  function $(id){ return document.getElementById(id); }
  function all(sel){ return Array.prototype.slice.call(document.querySelectorAll(sel)); }
  function text(id,v){ var e=$(id); if(e) e.textContent=(v===undefined||v===null||v==='')?'–':String(v); }
  function fmtBytes(n){ n=Number(n)||0; if(n>=1048576) return (n/1048576).toFixed(1).replace('.',',')+' MB'; if(n>=1024) return Math.round(n/1024)+' KB'; return n+' B'; }
  function fmtKb(n){ n=Number(n)||0; return (n/1024).toFixed(0)+' KB'; }
  function fmtAgo(sec){ if(sec===undefined||sec===null||sec<0) return 'noch nie'; if(sec<5) return 'gerade eben'; if(sec<60) return 'vor '+sec+' s'; if(sec<3600) return 'vor '+Math.floor(sec/60)+' min'; if(sec<86400) return 'vor '+Math.floor(sec/3600)+' h'; return 'vor '+Math.floor(sec/86400)+' Tagen'; }
  function fmtUptime(sec){ sec=Math.max(0,Math.round(Number(sec)||0)); var d=Math.floor(sec/86400), h=Math.floor((sec%86400)/3600), m=Math.floor((sec%3600)/60); if(d>0) return d+' T '+h+' h'; if(h>0) return h+' h '+m+' min'; if(m>0) return m+' min'; return sec+' s'; }
  function setBadge(el,label,tone){ if(!el) return; el.className='badge badge-'+tone; el.innerHTML='<span class="badge-dot"></span>'+label; }
  function errText(xhr){ try { var j=JSON.parse(xhr); return j.error || xhr; } catch(e){ return xhr || 'Unbekannter Fehler'; } }
  function request(path,opts){ opts=opts||{}; return fetch(path,opts).then(function(r){ return r.text().then(function(t){ if(!r.ok) throw new Error(errText(t) || ('HTTP '+r.status)); return t; }); }); }
  function post(path,body){ var opts={method:'POST'}; if(body!==undefined){ opts.headers={'Content-Type':'application/json'}; opts.body=JSON.stringify(body); } return request(path,opts); }

  // ---------- routing ----------
  function currentRoute(){ var h=location.hash.replace(/^#\/?/,'').split('?')[0].toLowerCase(); return ROUTES.indexOf(h)>=0 ? h : 'overview'; }
  function showRoute(){
    var r=currentRoute();
    ROUTES.forEach(function(id){ var el=$('page-'+id); if(el) el.classList.toggle('hidden', id!==r); });
    all('[data-route]').forEach(function(el){ el.classList.toggle('is-active', el.getAttribute('data-route')===r); });
    window.scrollTo(0,0);
  }
  window.addEventListener('hashchange', showRoute);

  // ---------- form ----------
  function applyBoardCapabilities(){
    all('.js-board').forEach(function(el){ el.textContent=boardFull; });
    all('.js-board-short').forEach(function(el){ el.textContent=boardShort; });
    var opt=$('printerTypeBixolonOption');
    if(opt){ opt.hidden=!classicBt; opt.disabled=!classicBt; }
    if(!classicBt && $('printerType')) $('printerType').value='0';
    var sub=$('targetSupportSub');
    if(sub) sub.textContent = classicBt
      ? 'Der '+boardFull+' unterstützt entweder den Clabel CT221B (Bluetooth LE, TSPL) oder den Bixolon SPP-R200II (Bluetooth Classic, ESC/POS).'
      : 'Der '+boardFull+' unterstützt nur den Clabel CT221B (Bluetooth LE, TSPL). Für den Bixolon SPP-R200II (Bluetooth Classic, ESC/POS) wird ein M5Stack Atom Lite benötigt.';
    var hint=$('targetHint');
    if(hint) hint.textContent = classicBt
      ? 'NimBLE (CT221B) und Bluetooth Classic (Bixolon) können auf dem ESP32 nicht gleichzeitig laufen. Nach dem Umschalten startet das Gerät neu und initialisiert nur den gewählten Funkstack.'
      : 'Der '+boardFull+' hat kein Bluetooth Classic und arbeitet daher ausschließlich mit dem Clabel CT221B per Bluetooth LE (NimBLE/TSPL).';
  }
  function applyTargetVisibility(type){
    var bix=classicBt && Number(type)===1;
    all('.js-ct-only').forEach(function(el){ el.classList.toggle('hidden', bix); });
    all('.js-bixolon-only').forEach(function(el){ el.classList.toggle('hidden', !bix); });
  }
  function fillForm(c){
    if(cfgLoaded) return;
    cfgLoaded=true;
    $('wifiSsid').value=c.wifiSsid||'';
    $('wifiPass').value='';
    $('wifiPass').placeholder=c.wifiPassSet ? 'gesetzt – leer = unverändert' : 'kein Passwort gesetzt';
    $('openNet').checked=!!c.openNetwork;
    $('wifiPass').disabled=$('openNet').checked;
    $('hostname').value=c.hostname||'bambutagger-labelbuddy';
    $('qlTape').value=c.qlTape||'50';
    $('rollWidthMm').value=c.rollWidthMm;
    $('printWidthMm').value=c.printWidthMm;
    $('labelHeightMm').value=c.labelHeightMm;
    $('gapMm').value=c.gapMm;
    $('mediaMode').value=String(c.mediaMode);
    $('density').value=c.density;
    $('speed').value=c.speed;
    $('orientation').value=String(c.orientation===undefined?0:c.orientation);
    $('fitMode').value=String(c.fitMode===undefined?0:c.fitMode);
    $('marginMm').value=(c.marginMm===undefined?1:c.marginMm);
    $('sendMediaSetup').checked=!!c.sendMediaSetup;
    $('btName').value=c.btName||'';
    $('btAddr').value=c.btAddr||'';
    $('printerType').value=String((classicBt && c.printerType===1)?1:0);
    $('bixolonAddr').value=c.bixolonAddr||'';
    $('bixolonPin').value=c.bixolonPin||'0000';
    $('bixolonChannel').value=(c.bixolonChannel===undefined?0:c.bixolonChannel);
    $('bixolonFeedMm').value=(c.bixolonFeedMm===undefined?3:c.bixolonFeedMm);
    applyTargetVisibility($('printerType').value);
  }

  // ---------- rendering ----------
  function render(st){
    lastStatus=st;
    if(st.board) boardFull=st.board;
    if(st.boardShort) boardShort=st.boardShort;
    if(typeof st.classicBt==='boolean') classicBt=st.classicBt;
    applyBoardCapabilities();
    all('.js-ota-manifest').forEach(function(el){ el.textContent=st.otaManifest||'firmware.json'; });
    var w=st.wifi||{}, b=st.ble||{}, q=st.ql||{}, t=st.test||{}, o=st.ota||{}, c=st.config||{};
    var pt=(classicBt && Number(c.printerType)===1)?1:0, isBix=pt===1, tname=isBix?'Bixolon SPP-R200II':'CT221B', tshort=isBix?'Bixolon':'CT221B';
    var ip=w.sta ? w.ip : (w.ap ? w.apIp : location.hostname);
    var obusy=!!(o.busy||otaReloading);
    var ready=b.connected && b.errorText==='Bereit' && !q.client;
    var tone=obusy?'warning':(q.client?'warning':(ready?'accent':'danger'));
    var lbl=obusy?(otaReloading?'NEUSTART LÄUFT':'UPDATE LÄUFT'):(q.client?'DRUCKAUFTRAG AKTIV':(ready?'BEREIT':(b.connected?(b.errorText||'FEHLER').toUpperCase():'GETRENNT')));
    setBadge($('heroBadge'),lbl,tone); setBadge($('railBadge'),lbl,tone); setBadge($('mobileBadge'),lbl,tone);
    var sd=$('sideDot'); if(sd) sd.className='conn-dot '+(b.connected?'is-on':(b.phase===1||b.phase===2?'is-demo':'is-off'));
    text('sideTitle', b.connected?'Bridge online':(b.phase===1||b.phase===2?'Bridge sucht '+tshort:'Bridge getrennt'));
    text('sideSub','v'+st.fw+' · '+ip);
    text('heroLinkLabel', isBix?'Bixolon (SPP)':'CT221B (BLE)');
    text('heroTargetLabel', tshort+'-Ziel');
    text('statPagesSub', 'An '+tshort+' gedruckt');
    text('qlHint', 'Die QL-Daten werden anschließend auf das Etikett des Bluetooth-Druckers eingepasst (max. 48 mm Druckbreite, kein Hochskalieren im proportionalen Modus).');
    if($('hostnameHint')) $('hostnameHint').textContent = isBix ? ('DHCP-Hostname: '+(st.host||'bambutagger-labelbuddy')+' · mDNS ist im Bixolon-Modus deaktiviert (RAM).') : 'Erreichbar als hostname.local (Kleinbuchstaben, Ziffern, Bindestrich).';
    text('mediaCardEyebrow', isBix?'Bixolon SPP-R200II':'CT221B');
    text('mediaCardSub', isBix ? 'Rollenbreite, Druckbreite, Etikettenhöhe und Ausrichtung bestimmen, wie das Bitmap als ESC/POS-Rasterbild an den SPP-R200II gesendet wird (203 dpi, 48 mm Druckbreite).' : 'Rollenbreite, Druckbreite, Etikettenhöhe und Ausrichtung bestimmen, wie das Bitmap an den CT221B gesendet wird.');
    if($('mediaBadge')){ $('mediaBadge').innerHTML='<span class="badge-dot"></span>'+(isBix?'ESC/POS 203 dpi':'TSPL 203 dpi'); }

    var ab=$('apBanner'); if(ab) ab.classList.toggle('hidden', !w.ap);
    if(w.ap){ text('apSsidTxt',w.apSsid); text('apPassTxt',w.apPass); }

    // hero
    text('heroMeta','v'+st.fw+' · '+(st.host||'bambutagger-labelbuddy')+'.local · '+ip);
    text('heroClient', q.client ? ('verbunden mit '+(q.clientIp||'Client')) : ('wartet auf Verbindung · Port '+q.port));
    var hb=$('heroBle'); if(hb){ hb.textContent=b.connected?(b.device||tname):(b.phaseText||'getrennt'); hb.className='state '+(b.connected?'ok':(b.phase===1||b.phase===2?'busy':'err')); }
    text('heroTape', q.tape+' · '+q.tapeLabel);
    text('heroTarget', c.printWidthMm ? (c.printWidthMm+' × '+c.labelHeightMm+' mm') : '–');
    var nb=$('heroNotice'), nt=$('heroNoticeTitle'), nx=$('heroNoticeText');
    if(nb){
      if(obusy){ nt.textContent=otaReloading?'Neustart läuft':'Firmware-Update läuft'; nx.textContent='Der Druck ist pausiert, bis das Update abgeschlossen ist.'; nb.className='notice is-warn'; }
      else if(!b.connected){ nt.textContent='Warte auf den '+tname; nx.textContent=b.lastError||('Der '+boardShort+' sucht per Bluetooth nach dem Drucker ('+tname+'). Sobald er verbunden ist, werden QL-600-Aufträge automatisch umgewandelt.'); nb.className='notice is-warn'; }
      else if(q.client){ nt.textContent='Druckauftrag wird verarbeitet'; nx.textContent='Die QL-600-Daten von '+(q.clientIp||'Client')+' werden umgewandelt und an den '+tname+' übertragen.'; nb.className='notice'; }
      else if(!ready){ nt.textContent=tname+' meldet: '+(b.errorText||'Fehler'); nx.textContent='Bitte Papier, Deckel und Druckerstatus prüfen.'; nb.className='notice is-warn'; }
      else { nt.textContent='Bridge ist verbunden'; nx.textContent='Der '+boardShort+' nimmt Brother-QL-600-Daten auf Port '+q.port+' entgegen und sendet sie als '+(isBix?'ESC/POS-Rasterbild':'TSPL-Bitmap')+' an den '+tname+'.'; nb.className='notice'; }
    }

    // overview stats + QL card
    text('statJobs', q.jobs||0); text('statPages', q.pages||0); text('statErrors', q.errors||0); text('statUptime', fmtUptime(st.uptime));
    text('statTape', q.tape); text('statTapeLabel','· '+q.tapeLabel);
    var addr=(w.sta ? w.ip : location.hostname)+':'+q.port;
    text('statAddress', addr); text('printerAddr', addr);
    text('printerJobs', q.jobs||0); text('printerPages', q.pages||0);
    text('statClient', q.client ? ('verbunden mit '+(q.clientIp||'Client')) : 'wartet auf Verbindung');
    text('statLast', q.lastPrintAgo>=0 ? (fmtAgo(q.lastPrintAgo)+' · '+(q.lastTape||'–')) : 'noch kein Druck');
    if(q.lastOutWidth>0) text('statLastPage', q.lastContentW+'×'+q.lastContentH+' Punkte auf '+q.lastOutWidth+'×'+q.lastOutRows+' · Faktor '+Number(q.lastScale).toFixed(2)+' · Quelle '+q.lastSrcRows+' Zeilen'); else text('statLastPage','–');
    text('statLastError', q.lastError||q.lastInfo||'–');

    // bluetooth card
    var bs=$('statBleState'); if(bs){ bs.textContent=b.phaseText; bs.className='state '+(b.connected?'ok':(b.phase===1||b.phase===2?'busy':'err')); }
    text('statBleName', b.connected?(b.device||'CT221B'):'–'); text('statBleAddr', b.addr||'–');
    text('statBleRadio', b.connected ? (b.rssi+' dBm · MTU '+b.mtu+' ('+Math.max(20,Math.min(244,b.mtu-3))+' B)') : '–');
    text('statBleBattery', (b.battery>=0?b.battery+' %':'unbekannt')+(b.ctStatusRaw>=0?' · Status 0x'+('0'+b.ctStatusRaw.toString(16).toUpperCase()).slice(-2):''));
    var sp=$('statPrinter'); if(sp){ sp.textContent=b.connected?(b.errorText||'Bereit'):(b.lastError||'nicht verbunden'); sp.className='state '+(b.connected&&b.errorText==='Bereit'?'ok':'err'); }
    setBadge($('bleCardBadge'), b.connected?'VERBUNDEN':(b.phase===1||b.phase===2?'SUCHE …':'GETRENNT'), b.connected?'accent':(b.phase===1||b.phase===2?'warning':'danger'));

    // Bixolon card
    var bxs=$('bixStatState'); if(bxs){ bxs.textContent=b.phaseText; bxs.className='state '+(b.connected?'ok':(b.phase===1||b.phase===2?'busy':'err')); }
    text('bixStatName', b.connected?'Bixolon SPP-R200II':'–');
    text('bixStatAddr', b.addr||c.bixolonAddr||'–');
    text('bixStatMode', (c.mediaMode===2?'Receipt-Modus (Endlos) · Vorschub '+(c.bixolonFeedMm===undefined?3:c.bixolonFeedMm)+' mm':'Label-Modus (Gap/Schwarzmarke)'));
    setBadge($('bixCardBadge'), b.connected?'VERBUNDEN':(b.phase===1||b.phase===2?'VERBINDE …':'GETRENNT'), b.connected?'accent':(b.phase===1||b.phase===2?'warning':'danger'));

    // network page
    var netReady=!!w.sta;
    text('netSsid', w.sta ? w.ssid : (w.ap ? 'Hotspot-Modus' : 'Kein WLAN'));
    text('netSsidRow', w.sta ? w.ssid : '–');
    text('statNetIp', w.sta ? w.ip : '–');
    text('statNetRssi', w.sta ? (w.rssi+' dBm') : '–');
    text('statNetAp', w.ap ? ('Aktiv · '+w.apSsid+' · '+w.apIp) : 'inaktiv');
    text('statHost', (st.host||'bambutagger-labelbuddy')+'.local'); text('statNetMdns', (st.host||'bambutagger-labelbuddy')+'.local');
    setBadge($('netBadge'), netReady ? (w.ap?'WLAN + HOTSPOT':'WLAN VERBUNDEN') : (w.ap?'HOTSPOT-MODUS':'GETRENNT'), netReady?'accent':(w.ap?'warning':'danger'));

    // firmware page
    text('statFw','v'+st.fw); text('fwBadge','v'+st.fw); text('fwChip', st.chip||'ESP32'); text('fwCpu',(st.cpuMhz||240)+' MHz');
    text('fwHost',(st.host||'bambutagger-labelbuddy')+'.local'); text('fwUptime', fmtUptime(st.uptime)); text('fwMac', st.mac||'–');
    var ramTotal=Number(st.heapTotal)||1, ramFree=Number(st.heap)||0, ramPct=Math.max(0,Math.min(100,Math.round((ramTotal-ramFree)*100/ramTotal)));
    if($('ramBar')) $('ramBar').style.width=ramPct+'%';
    text('ramText', fmtBytes(ramTotal-ramFree)+' / '+fmtBytes(ramTotal)+' ('+ramPct+' %)');
    var sketch=Number(st.sketch)||0, flashTotal=sketch+(Number(st.freeSketch)||0), flashPct=flashTotal>0?Math.min(100,Math.round(sketch*100/flashTotal)):0;
    if($('flashBar')) $('flashBar').style.width=flashPct+'%';
    text('flashText', flashPct ? (fmtKb(sketch)+' / '+fmtKb(flashTotal)+' ('+flashPct+' %)') : '–');

    // OTA
    text('otaCurrent','v'+(o.current||st.fw)); text('otaLatest', o.latest?('v'+o.latest):'–');
    var rl=$('otaReleaseLink'); if(rl){ if(o.releaseUrl){ rl.href=o.releaseUrl; rl.classList.remove('hidden'); } else { rl.classList.add('hidden'); rl.removeAttribute('href'); } }
    var ost=$('otaStatus');
    if(otaReloading){ if(ost){ ost.textContent='Neustart läuft – Verbindung wird wiederhergestellt …'; ost.className='state busy'; } setBadge($('otaBadge'),'NEUSTART','warning'); }
    else {
      var ostatus=o.status||(o.busy?'Update läuft …':'Noch nicht nach Updates gesucht.');
      var ocls=o.busy?'busy':(o.available?'warn':(ostatus.indexOf('Fehler:')===0?'err':(o.checked?'ok':'')));
      if(ost){ ost.textContent=ostatus; ost.className='state '+ocls; }
      setBadge($('otaBadge'), o.busy ? (o.percent?o.percent+' %':'LÄUFT …') : (o.available ? 'UPDATE VERFÜGBAR' : (o.checked ? (ocls==='err'?'FEHLER':'AKTUELL') : 'NICHT GEPRÜFT')), o.busy?'warning':(o.available?'warning':(ocls==='err'?'danger':(o.checked?'accent':'muted'))));
    }
    var showBar=!!(o.busy && o.percent>0); if($('otaProgressWrap')) $('otaProgressWrap').style.display=showBar?'':'none';
    if($('otaBar')) $('otaBar').style.width=Math.max(0,Math.min(100,Number(o.percent)||0))+'%';
    var bc=$('btnOtaCheck'), bu=$('btnOtaUpdate');
    if(bc){ bc.disabled=obusy||saving||rebooting; bc.textContent=(o.busy&&!o.available)?'Suche läuft …':'Erneut prüfen'; }
    if(bu){ bu.disabled=obusy||!o.available||saving||rebooting; bu.textContent=(o.busy&&o.available)?('Update läuft … '+(o.percent?o.percent+' %':'')):(o.available&&o.latest?('Version v'+o.latest+' installieren'):'Update installieren'); }
    if(otaWatch && !otaReloading){ if(o.busy) otaSawBusy=true; else if(otaSawBusy){ otaWatch=false; otaReloading=true; setTimeout(function(){ location.reload(); }, 700); } }

    // test print + buttons
    var bt=$('btnTest'); if(bt){ bt.disabled=!!t.busy||obusy||saving||rebooting; var btl=$('btnTestLabel'); if(btl) btl.textContent=t.busy?'Testdruck läuft …':'Testetikett senden'; }
    var tm=$('statTestMsg');
    if(tm){ if(t.busy){ tm.textContent='Testetikett wird an den '+tname+' gesendet …'; tm.style.color='var(--warning)'; } else if(t.message){ tm.textContent=(t.ok?'✓ ':'✗ ')+t.message; tm.style.color=t.ok?'var(--accent)':'#ff9ba6'; } else { tm.textContent=''; } }
    all('.js-save').forEach(function(btn){ btn.disabled=saving||rebooting||busyNow(o); });
    if($('btnReboot')) $('btnReboot').disabled=saving||rebooting||obusy||!!o.busy;
    if($('btnReconnect')) $('btnReconnect').disabled=saving||rebooting||obusy||!!o.busy;
    if($('btnForget')) $('btnForget').disabled=saving||rebooting||obusy||!!o.busy;
    if($('btnBixReconnect')) $('btnBixReconnect').disabled=saving||rebooting||obusy||!!o.busy;
    if($('btnBtScan')) $('btnBtScan').disabled=saving||rebooting||obusy||!!o.busy;
    if($('btnBixCalibrate')) $('btnBixCalibrate').disabled=saving||rebooting||obusy||!!o.busy||!isBix||!b.connected||Number(c.mediaMode)===2;

    // live rail
    var bridgeAddr=w.sta ? w.ip : (w.ap ? w.apIp : '–');
    if($('railNodeClient')) $('railNodeClient').className='gw-node '+(q.client?'is-on':'is-on');
    if($('railNodeBridge')) $('railNodeBridge').className='gw-node is-on';
    if($('railNodePrinter')) $('railNodePrinter').className='gw-node '+(b.connected?'is-on':(b.phase===1||b.phase===2?'is-mid':'is-off'));
    ['railLinkDot1','railLinkDot2','railLinkDot3','railLinkDot4'].forEach(function(id,i){ var e=$(id); if(e) e.className='gw-link-dot '+((i<2||b.connected)?'is-on':''); });
    text('railClientSub', q.client ? ('verbunden · '+(q.clientIp||'Client')) : 'BambuTagger · Port '+q.port);
    text('railBridgeSub', bridgeAddr+' · '+(st.host||'bambutagger-labelbuddy')+'.local');
    text('railPrinterName', tshort); text('railServiceName', tshort);
    text('railPrinterSub', b.connected ? (isBix ? 'Bixolon SPP-R200II · SPP' : ((b.device||'CT221B')+' · '+(b.rssi||0)+' dBm')) : (b.lastError||b.phaseText||'nicht verbunden'));
    text('railWifiVal', w.sta ? w.ssid : (w.ap?'Hotspot-Modus':'Getrennt')); text('railWifiSub', w.sta ? ((w.rssi||0)+' dBm · '+w.ip) : (w.ap?w.apSsid:'Kein WLAN'));
    text('railQlVal', q.tape); text('railQlSub', q.tapeLabel);
    if($('railClientBadge')){ $('railClientBadge').className='badge '+(q.client?'badge-accent':'badge-neutral'); $('railClientBadge').textContent=q.client?'1 / 1':'0 / 1'; }
    if($('railBleBadge')){ $('railBleBadge').className='badge '+(b.connected?'badge-accent':(b.phase===1||b.phase===2?'badge-warning':'badge-danger')); $('railBleBadge').textContent=b.connected?(isBix?'SPP':(b.battery>=0?b.battery+' %':'OK')):'–'; }
    if($('railBleSub')) $('railBleSub').textContent=b.connected?(isBix?'Bluetooth Classic · SPP':('Bluetooth LE · MTU '+(b.mtu||'–'))):(isBix?'Bluetooth Classic':'Bluetooth LE');
    if($('railOtaBadge')){ $('railOtaBadge').className='badge '+(o.busy?'badge-warning':(o.available?'badge-warning':(o.checked?'badge-accent':'badge-neutral'))); $('railOtaBadge').textContent=o.busy?(o.percent?o.percent+' %':'läuft'):(o.available?'Update':(o.checked?'aktuell':'–')); }
    text('railAddr', bridgeAddr); text('railHost', (st.host||'bambutagger-labelbuddy')+'.local'); text('railFw','v'+st.fw); text('railUptime', fmtUptime(st.uptime));
    text('railTape', q.tape); text('railLast', q.lastPrintAgo>=0 ? fmtAgo(q.lastPrintAgo) : 'noch nie');
    text('footFw','v'+st.fw);

    if(st.config) fillForm(st.config);
  }
  function busyNow(o){ return !!o.busy; }

  function refresh(){
    if(rebooting) return;
    request('/api/status').then(function(txt){
      var st; try{ st=JSON.parse(txt); }catch(e){ console.error(e); return; }
      render(st);
    }).catch(function(){
      if(otaWatch||otaReloading){
        var ost=$('otaStatus'); if(ost){ ost.textContent='Neustart läuft – Verbindung wird wiederhergestellt …'; ost.className='state busy'; }
        if($('otaProgressWrap')) $('otaProgressWrap').style.display='none';
        setBadge($('railBadge'),'NEUSTART LÄUFT','warning'); setBadge($('heroBadge'),'NEUSTART LÄUFT','warning'); setBadge($('mobileBadge'),'NEUSTART LÄUFT','warning');
        return;
      }
      if(!rebooting){ var sd=$('sideDot'); if(sd) sd.className='conn-dot is-off'; text('sideTitle','Bridge nicht erreichbar'); }
    });
  }

  function loadLogs(){
    request('/api/logs').then(function(txt){
      var pre=$('log'); if(!pre) return;
      var stick=pre.scrollTop+pre.clientHeight>=pre.scrollHeight-40;
      pre.textContent=txt||'(leer)';
      if(stick) pre.scrollTop=pre.scrollHeight;
    }).catch(function(){});
  }

  // ---------- actions ----------
  function saveConfig(){
    if(saving) return;
    var open=$('openNet').checked, pass=$('wifiPass').value;
    var payload={
      wifiSsid:$('wifiSsid').value.trim(), openNetwork:open, hostname:$('hostname').value.trim().toLowerCase(),
      qlTape:$('qlTape').value, rollWidthMm:Number($('rollWidthMm').value), printWidthMm:Number($('printWidthMm').value),
      labelHeightMm:Number($('labelHeightMm').value), gapMm:Number($('gapMm').value), mediaMode:Number($('mediaMode').value),
      density:Number($('density').value), speed:Number($('speed').value), orientation:Number($('orientation').value),
      fitMode:Number($('fitMode').value), marginMm:Number($('marginMm').value), sendMediaSetup:$('sendMediaSetup').checked,
      btName:$('btName').value.trim(), btAddr:$('btAddr').value.trim(),
      printerType:classicBt?Number($('printerType').value):0, bixolonAddr:$('bixolonAddr').value.trim(),
      bixolonPin:$('bixolonPin').value.trim(), bixolonChannel:Number($('bixolonChannel').value),
      bixolonFeedMm:Number($('bixolonFeedMm').value)
    };
    if(!open && pass.length>0) payload.wifiPass=pass;
    all('.js-save-msg').forEach(function(m){ m.className='msg'; m.textContent='Speichere …'; });
    all('.js-save').forEach(function(b){ b.disabled=true; });
    post('/api/config',payload).then(function(){
      saving=true; rebooting=true;
      all('.js-save-msg').forEach(function(m){ m.className='msg ok'; m.textContent='Gespeichert. Der '+boardShort+' startet neu …'; });
      setTimeout(function(){ location.reload(); }, 8000);
    }).catch(function(e){
      saving=false;
      all('.js-save-msg').forEach(function(m){ m.className='msg err'; m.textContent=e.message||String(e); });
      all('.js-save').forEach(function(b){ b.disabled=false; });
    });
  }
  all('.js-save').forEach(function(b){ b.addEventListener('click', saveConfig); });

  if($('btnReboot')) $('btnReboot').addEventListener('click', function(){
    if(!confirm(boardFull+' wirklich neu starten?')) return;
    var btn=this; btn.disabled=true;
    post('/api/reboot').then(function(){
      rebooting=true; saving=true;
      all('.js-save-msg').forEach(function(m){ m.className='msg ok'; m.textContent='Gerät startet neu …'; });
      setTimeout(function(){ location.reload(); }, 7000);
    }).catch(function(e){ btn.disabled=false; alert(e.message||String(e)); });
  });

  if($('btnTest')) $('btnTest').addEventListener('click', function(){
    var tm=$('statTestMsg'); if(tm){ tm.style.color='var(--warning)'; tm.textContent='Testdruck wird angefordert …'; }
    this.disabled=true;
    post('/api/test').then(function(){ setTimeout(refresh,350); setTimeout(refresh,2500); setTimeout(refresh,6000); })
      .catch(function(e){ if(tm){ tm.style.color='#ff9ba6'; tm.textContent=e.message||String(e); } if($('btnTest')) $('btnTest').disabled=false; });
  });

  if($('btnReconnect')) $('btnReconnect').addEventListener('click', function(){
    var e=this; e.disabled=true;
    post('/api/ble/reconnect').then(function(){ setTimeout(refresh,300); setTimeout(refresh,2000); setTimeout(refresh,6000); setTimeout(refresh,9000); })
      .catch(function(err){ alert(err.message||err); e.disabled=false; });
  });

  if($('btnForget')) $('btnForget').addEventListener('click', function(){
    if(!confirm('Gespeicherte BLE-Adresse löschen und den CT221B neu suchen?')) return;
    post('/api/ble/forget').then(function(){ setTimeout(refresh,300); setTimeout(refresh,2500); setTimeout(refresh,7000); })
      .catch(function(err){ alert(err.message||err); });
  });

  if($('btnBixReconnect')) $('btnBixReconnect').addEventListener('click', function(){
    var e=this; e.disabled=true;
    post('/api/ble/reconnect').then(function(){ setTimeout(refresh,300); setTimeout(refresh,2500); setTimeout(refresh,6000); setTimeout(refresh,10000); })
      .catch(function(err){ alert(err.message||err); e.disabled=false; });
  });

  if($('btnBixCalibrate')) $('btnBixCalibrate').addEventListener('click', function(){
    if(!confirm('Label-Kalibrierung starten? Der Bixolon zieht dabei 3 Etiketten ein.')) return;
    var btn=this, msg=$('bixCalMsg'); btn.disabled=true; if(msg){ msg.style.color='var(--warning)'; msg.textContent='Kalibrierung wird gesendet …'; }
    post('/api/bixolon/calibrate').then(function(){
      if(msg){ msg.style.color='var(--accent)'; msg.textContent='Kalibrierung gestartet – 3 Etiketten werden eingezogen.'; }
      setTimeout(refresh,600); setTimeout(refresh,4000);
    }).catch(function(err){ if(msg){ msg.style.color='#ff9ba6'; msg.textContent=err.message||String(err); } btn.disabled=false; });
  });

  if($('btnBtScan')) $('btnBtScan').addEventListener('click', function(){
    var btn=this, box=$('btScanResults'); btn.disabled=true; btn.textContent='Suche läuft (ca. 6 s) …';
    if(box) box.innerHTML='';
    request('/api/bt/scan').then(function(txt){
      var list=JSON.parse(txt); if(box){ box.innerHTML='';
        if(!list.length){ var sp=document.createElement('span'); sp.className='field-hint'; sp.textContent='Keine Bluetooth-Geräte gefunden. Drucker eingeschaltet und in Reichweite?'; box.appendChild(sp); }
        list.forEach(function(d){
          var b=document.createElement('button'); b.type='button'; b.className='btn btn-outline btn-sm';
          b.textContent=(d.name?d.name:'(ohne Namen)')+' · '+d.addr+' · '+d.rssi+' dBm';
          b.addEventListener('click', function(){ if($('bixolonAddr')) $('bixolonAddr').value=d.addr; });
          box.appendChild(b);
        });
      }
      setTimeout(refresh,400);
    }).catch(function(e){ if(box){ box.innerHTML=''; var sp=document.createElement('span'); sp.className='field-hint'; sp.style.color='#ff9ba6'; sp.textContent=e.message||String(e); box.appendChild(sp); } })
      .finally(function(){ btn.disabled=false; btn.textContent='Bluetooth-Geräte suchen'; });
  });

  if($('printerType')) $('printerType').addEventListener('change', function(){ applyTargetVisibility(this.value); });

  if($('btnScan')) $('btnScan').addEventListener('click', function(){
    var btn=this, hint=$('scanHint');
    btn.disabled=true; btn.textContent='Suche …'; if(hint){ hint.textContent='WLAN-Netze werden gescannt (ca. 3–5 s) …'; hint.style.color=''; }
    request('/api/scan/wifi').then(function(txt){
      var list=JSON.parse(txt), dl=$('wifiNets'); dl.innerHTML='';
      list.forEach(function(n){ var o=document.createElement('option'); o.value=n.ssid; o.label=n.ssid+'  ('+n.rssi+' dBm'+(n.enc?', verschlüsselt':', offen')+')'; dl.appendChild(o); });
      if(hint) hint.textContent=list.length ? (list.length+' Netzwerke gefunden – Namen aus der Liste wählen oder eintippen.') : 'Keine WLAN-Netzwerke gefunden.';
    }).catch(function(e){ if(hint){ hint.style.color='#ff9ba6'; hint.textContent='Scan fehlgeschlagen: '+(e.message||e); } })
      .finally(function(){ btn.disabled=false; btn.textContent='Netzwerke scannen'; });
  });

  if($('openNet')) $('openNet').addEventListener('change', function(){ var open=this.checked; $('wifiPass').disabled=open; if(open) $('wifiPass').value=''; });
  if($('hostname')) $('hostname').addEventListener('blur', function(){ this.value=this.value.trim().toLowerCase(); });

  if($('btnCopy')) $('btnCopy').addEventListener('click', function(){
    var t=$('statAddress').textContent, b=this;
    function done(ok){ b.textContent=ok?'Kopiert ✓':'Kopieren fehlgeschlagen'; setTimeout(function(){ b.textContent='Adresse kopieren'; }, 1600); }
    if(navigator.clipboard && navigator.clipboard.writeText){ navigator.clipboard.writeText(t).then(function(){done(true);}, function(){done(false);}); } else done(false);
  });

  if($('btnOtaCheck')) $('btnOtaCheck').addEventListener('click', function(){
    var bc=this, ost=$('otaStatus');
    bc.disabled=true; bc.textContent='Suche läuft …';
    if(ost){ ost.className='state busy'; ost.textContent='Suche nach Update auf GitHub …'; }
    setBadge($('otaBadge'),'SUCHE …','warning');
    post('/api/ota/check').then(function(){ refresh(); setTimeout(refresh,1500); setTimeout(refresh,4000); setTimeout(refresh,9000); })
      .catch(function(e){ if(ost){ ost.className='state err'; ost.textContent=e.message||String(e); } bc.disabled=false; bc.textContent='Erneut prüfen'; });
  });

  if($('btnOtaUpdate')) $('btnOtaUpdate').addEventListener('click', function(){
    if(!confirm('Firmware-Update von GitHub installieren? Der Druck pausiert und der '+boardShort+' startet danach neu.')) return;
    var bu=this, ost=$('otaStatus');
    bu.disabled=true; otaWatch=true; otaSawBusy=false; otaReloading=false;
    if(ost){ ost.className='state busy'; ost.textContent='Update wird angefordert …'; }
    setBadge($('otaBadge'),'STARTET …','warning');
    post('/api/ota/update').then(function(){ setTimeout(refresh,500); setTimeout(refresh,2000); })
      .catch(function(e){ otaWatch=false; if(ost){ ost.className='state err'; ost.textContent=e.message||String(e); } bu.disabled=false; });
  });

  if($('btnLogRefresh')) $('btnLogRefresh').addEventListener('click', loadLogs);

  showRoute(); refresh(); loadLogs();
  setInterval(refresh, 2000);
  setInterval(function(){ if(!document.hidden) loadLogs(); }, 3500);
})();
</script>
</body>
</html>
)CTHTML";
