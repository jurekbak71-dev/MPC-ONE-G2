from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image
import json
R=Path(__file__).resolve().parents[1]
a=json.loads((R/'asset_manifest.json').read_text()); d=json.loads((R/'parameter_map.json').read_text())
for k,v in a.items():
 im=Image.open(R/v['file']); assert im.size==(v['width'],v['height']);assert v['height']==v['frame_height']*v['frames']; im.verify()
assert len(set(x['id'] for x in d['parameters']))==len(d['parameters'])
assert all(len(b['params'])==4 for bs in d['banks'].values() for b in bs)
log=[]
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox']); p=b.new_page(viewport={'width':1280,'height':628},device_scale_factor=1); errors=[];p.on('pageerror',lambda e: errors.append(str(e)))
 p.goto((R/'Magnetic_GUI.html').as_uri());p.wait_for_timeout(250)
 for page in d['banks']:
  p.locator(f'[data-tab="{page}"]').click();p.wait_for_timeout(100)
  assert p.locator('#devicePanel').bounding_box()['height']<=350
  for i,bank in enumerate(d['banks'][page]):
   p.locator(f'[data-bank="{i}"]').click()
   assert p.locator('[data-knob]').count()==4
   for x in bank['params']:
    assert p.locator(f'[data-knob="{x["id"]}"]').count()==1
  p.locator('[data-bank="0"]').click()
  p.screenshot(path=str(R/'previews'/f'{page}.png'))
  log.append('PASS: '+page+' — all banks and four Q-Link controls')
 # head toggle, touch XY, knob keyboard
 p.locator('[data-tab="ECHO"]').click();button=p.locator('[data-head="2"]');before=button.get_attribute('class');button.click();assert button.get_attribute('class')!=before
 p.locator('[data-knob="e_time"]').focus();v=p.locator('[data-knob="e_time"]').get_attribute('aria-valuenow');p.keyboard.press('ArrowUp');assert p.locator('[data-knob="e_time"]').get_attribute('aria-valuenow')!=v
 p.locator('#xy').click(position={'x':120,'y':70});assert p.locator('#xVal').inner_text()!='X 320 ms'
 log.append('PASS: Head toggle, keyboard Q-Link control and XY')
 # change device
 p.locator('[data-tab="LO-FI"]').click();p.locator('[data-param="l_device"]').select_option('6');assert 'HI-FI' in p.locator('.device-name').inner_text()
 # all eight echo heads parameter banks verified above; pad momentary toggle
 p.locator('[data-tab="PERFORMANCE"]').click();pad=p.locator('[data-pad="e_stop"]');box=pad.bounding_box();p.mouse.move(box['x']+box['width']/2,box['y']+box['height']/2);p.mouse.down();assert 'active' in pad.get_attribute('class');p.mouse.up();assert 'active' not in pad.get_attribute('class')
 # routing
 before=p.locator('[data-route]').all_text_contents();p.locator('[data-down="0"]').click();after=p.locator('[data-route]').all_text_contents();assert before!=after
 # preset save and reload
 p.locator('#save').click();p.locator('#presetName').fill('Test scene');p.locator('#commitPreset').click();assert p.locator('#preset').input_value()=='Test scene'
 # verify animation changes
 p.locator('[data-tab="TAPE"]').click();v=p.locator('.rot').first.get_attribute('style');p.wait_for_timeout(150);assert p.locator('.rot').first.get_attribute('style')!=v
 # responsive layout
 p.set_viewport_size({'width':800,'height':480});p.wait_for_timeout(100);bb=p.locator('#shell').bounding_box();assert bb['width']<=800.1 and bb['height']<=480.1
 assert not errors,errors
 log+=['PASS: Lo-Fi model selector, momentary pad, chain reorder, in-session preset, reel animation, scaled 800×480','PASS: no uncaught browser errors']
 b.close()
log.append(f'PASS: {len(a)} PNG assets verified; {len(d["parameters"])} unique proposed parameter IDs; {sum(len(x) for x in d["banks"].values())} banks')
(R/'TEST_RESULTS.txt').write_text('\n'.join(log)+'\n')
print('\n'.join(log))
