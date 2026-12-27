import subprocess,json,gzip,urllib.request
from pathlib import Path
root=Path('build/validation/thriller-preset');state=json.loads((root/'network-state.json').read_text());cli='/home/deepdevjose/.npm/_npx/31e32ef8478fbf80/node_modules/.bin/playwright-cli'
report=json.loads((root/'live.json').read_text())
def cmd(args,timeout=25):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=timeout)
code='''async (page) => {
  await page.getByRole('button',{name:'Drive BB-001',exact:true}).click();
  await page.getByRole('button',{name:'Customize',exact:true}).click();
  await page.getByRole('button',{name:'Play Thriller · Michael Jackson',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('#midi-title').textContent==='Thriller · Michael Jackson');
  await page.waitForFunction(()=>document.querySelector('#midi-status').textContent.startsWith('Playing on the robot'),{},{timeout:50000});
  const data=await page.evaluate(()=>({title:document.querySelector('#midi-title').textContent,fileCount:document.querySelector('#midi-file').files.length,selectedChannel:midiTracks[Number(document.querySelector('#midi-track').value)].channel,firstFrequency:midiSong.notes[0][0],eventCount:midiSong.notes.length,robot:fleet.robots.find(r=>r.id===owned)}));
  if(data.fileCount!==0||data.firstFrequency===0||data.selectedChannel!==4||!data.robot.midi_playing)throw Error('Preset did not play correctly');
  await page.locator('#midi-preset').scrollIntoViewIfNeeded();
  await page.screenshot({path:'output/playwright/thriller-preset-live.png'});
  await page.getByRole('button',{name:'Stop music',exact:true}).click();
  await page.waitForFunction(()=>!fleet.robots.find(r=>r.id===owned)?.midi_playing);
  await page.getByRole('button',{name:'Finish driving',exact:true}).first().click();
  await page.waitForFunction(()=>document.body.getAttribute('data-view')==='gallery');
  return {title:data.title,fileCount:data.fileCount,channel:data.selectedChannel,notes:data.eventCount,firstFrequency:data.firstFrequency,playingConfirmed:data.robot.midi_playing,released:true};
}'''
try:
 cmd(['nmcli','connection','up','id',state['profile'],'ifname',state['iface']])
 result=cmd([cli,'-s=bfcs-thriller','goto','http://192.168.4.1/'],20);(root/'browser-goto.log').write_text(result)
 result=cmd([cli,'-s=bfcs-thriller','snapshot'],12);(root/'browser-snapshot.log').write_text(result)
 result=cmd([cli,'-s=bfcs-thriller','run-code',code],70);(root/'browser-live.log').write_text(result);print(result,flush=True)
 if '### Error' in result:raise AssertionError('Browser UI check failed')
 report['browser_preset_playback_passed']=True;report['motor_commands_sent']=0;report['pass']=True
except Exception as error:report.update({'pass':False,'error':repr(error)});raise
finally:
 try:cmd([cli,'-s=bfcs-thriller','close'],10)
 except Exception:pass
 cmd(['nmcli','connection','up','id',state['previous'],'ifname',state['iface']]);report['previous_network_restored']=True
 cmd(['nmcli','connection','delete','id',state['profile']])
 (root/'live.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report),flush=True)
