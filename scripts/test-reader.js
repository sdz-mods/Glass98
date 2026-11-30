var fso=new ActiveXObject('Scripting.FileSystemObject');
var root=fso.GetParentFolderName(WScript.ScriptFullName);
function read(n){var f=fso.OpenTextFile(root+'\\'+n,1);var s=f.ReadAll();f.Close();return s;}
function check(v,s){if(!v)throw new Error(s);}
var window=this;window.location={href:'file:///C:/GLASS98/GLASS.HTM'};
var baseHref='';
var document={getElementsByTagName:function(tag){check(tag=='base','BASE element');return baseHref?[{href:baseHref}]:[];}};
var fixture={ 'RUNSTATE.JS':'var desktopPaused=0;', 'DATA.JS':"var sampleTime=123;var snapshot='a|b';", 'EXTRA.JS':"var gpuInfo={name:'GPU',used:10};var extraTime=124;var resources={system:80,user:81,gdi:90};var networks=[{rx:42}];var glassClipboardData={state:0,text:'',truncated:0};" };
var lastURL='';var requests=0,currentFile='',missing=false;
var fake={open:function(method,url,async){check(method=='GET'&&!async,'local synchronous request');lastURL=url;currentFile=/\/([^/]+)\?v=/.exec(url)[1];},send:function(){requests++;if(missing)throw new Error('missing');this.responseText=fixture[currentFile]||'';}};
var ActiveXObject=function(name){check(name=='Microsoft.XMLHTTP','reader');return fake;};
var widgetSource=read('../gadgets/glass/WIDGETS.JS');
eval(widgetSource.split('/* IE6-compatible desktop UI.')[0]);
requestTelemetry(7);check(!glassTransportError,'read');check(sampleTime===123&&snapshot==='a|b','basic data');check(resources.user===81&&networks[0].rx===42,'objects');check(glassClipboardData.state===0,'clipboard');
check(gpuInfo.name==='GPU'&&gpuInfo.used===10,'GPU initial sample');
var before=resources;requestTelemetry(4);check(resources===before,'unchanged input is not evaluated');
fixture['EXTRA.JS']='var gpuInfo={name:"GPU",used:20};var resources={user:73};var extraTime=125;';requestTelemetry(4);check(resources.user===73&&extraTime===125,'new input');
check(gpuInfo.used===20,'GPU updated sample');
missing=true;requestTelemetry(2);check(glassTransportError&&sampleTime===123,'missing file retains last sample');missing=false;fixture['DATA.JS']='var sampleTime=456;';requestTelemetry(2);check(!glassTransportError&&sampleTime===456,'recovery');
fixture['PREFS.JS']='var savedOptions={mode:1};';requestTelemetry(8);savedOptions.mode=2;requestTelemetry(8);check(savedOptions.mode===1,'preferences restore optimistic edits');
window.location.href='file:///C:/Documents%20and%20Settings/Admin/Application%20Data/Microsoft/Internet%20Explorer/Desktop.htt';
baseHref='C:\\GLASS98\\GLASS.HTM';fixture['DATA.JS']='var sampleTime=789;';requestTelemetry(2);check(sampleTime===789&&lastURL.indexOf('file:///C:/GLASS98/DATA.JS?v=')===0,'XP Desktop.htt uses BASE path');
baseHref='C:\\Glass98\\DATA.JS';requestTelemetry(2);check(lastURL.indexOf('file:///C:/Glass98/DATA.JS?v=')===0,'DOS absolute path normalization');
baseHref='file://C:\\Glass98\\DATA.JS';requestTelemetry(2);check(lastURL.indexOf('file:///C:/Glass98/DATA.JS?v=')===0,'IE file path normalization');
var count=requests;baseHref='https://example.invalid/DATA.JS';requestTelemetry(2);check(requests===count&&glassTransportError,'no network requests');
new Function(widgetSource);
WScript.Echo('PASS: Active Desktop BASE paths, scoped evaluation, plain data, unchanged cache, missing-file recovery, local-only access, JScript syntax');
