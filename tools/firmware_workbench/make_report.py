import pathlib,json
p=pathlib.Path(__file__).resolve().parent
report=json.loads((p/'private_report.json').read_text(encoding='utf-8'))
base=(p/'Workbench.html').read_text(encoding='utf-8')
code='data='+json.dumps(report,separators=(',',':')).replace('</','<\\/')+';'+'''$('pair').replaceChildren(...data.pairs.map(p=>new Option(String(p.pair).padStart(2,'0'),p.pair)));$('state').textContent=data.pairs.length+' PAIRS LOADED / '+data.pin.slice(0,8);render();'''
(p/'Workbench-Report.html').write_text(base.replace('</script>',code+'</script>'),encoding='utf8')
