// Run with Playwright installed and its Chromium and WebKit browsers available.
const {chromium,webkit} = require('playwright');
const assert = require('node:assert/strict');
const {pathToFileURL} = require('node:url');
const url = process.argv[2] || pathToFileURL('docs/index.html').href;

async function check(engine) {
  const browser = await engine.launch();
  try {
    const page = await browser.newPage();
    page.setDefaultTimeout(5000);
    const errors = [];
    page.on('pageerror', e => { errors.push(e); console.error(e); });
    page.on('console', m => { if(m.type()==='error') console.error(m.text().slice(0,200)); });
    const press = key => page.keyboard.press(key);
    const screen = async name => {
      await page.waitForFunction(name => document.querySelector('output').textContent.startsWith(name),name);
      assert.equal(await page.locator('button, select, a, input:visible').count(),0);
      console.log(engine.name(),name);
    };
    const frame = () => page.locator('canvas').evaluate(c => c.toDataURL());
    const snap = name => page.locator('canvas').screenshot({path:'build/'+engine.name()+'-'+name+'.png'});
    // Compare the highlighted format row, excluding the time in the header.
    const formatRow = () => page.locator('canvas').evaluate(c =>
      Array.from(c.getContext('2d').getImageData(325,131,160,24).data).join(','));
    let savedFormat;
    const at = (h,m) => page.clock.setFixedTime(new Date(2026,11,14,h,m));
    await at(8,54);
    await page.goto(url);
    await screen('● Local time');
    await at(8,55);
    await screen('Meeting reminder');
    await snap('reminder');
    const countdown = () => page.locator('canvas').evaluate(c =>
      Array.from(c.getContext('2d').getImageData(176,241,288,28).data).join(','));
    const five = await countdown();
    await at(8,56);
    await press('Space');
    await screen('Meeting reminder');
    assert.notEqual(await countdown(),five);
    await at(9,0);
    await screen('● Local time');
    await at(11,59);
    await screen('Meeting reminder');
    await press('Escape');
    await screen('● Local time');
    await at(12,0);
    await page.screenshot({path:'build/'+engine.name()+'-clock-page.png'});
    assert(await page.evaluate(()=>document.body.scrollHeight<=innerHeight));
    await press('Space');
    await screen('Menu');
    await press('Tab');
    await screen('Clock keys');
    await press('Escape');
    for (const command of ['Weather','Today','Settings','About']) {
      await page.keyboard.type(command);
      await press('Enter');
      await screen(command);
      await snap(command);
      if(command==='Today'){
        const before = await frame();
        await press('ArrowRight');
        assert(before!==await frame());
      }
      if(command==='Settings'){
        await press('ArrowDown');
        const before = await formatRow();
        await press('ArrowRight');
        savedFormat = await formatRow();
        assert.notEqual(before,savedFormat);
        await press('Tab');
        await press('Tab');
        for(let i=0;i<4;i++)await press('ArrowDown');
        await press('ArrowRight'); // Reminder from 5 to 10 minutes
      }
      await press('Escape');
      await screen('Menu');
    }
    await press('Escape');
    await screen('● Local time');
    await at(14,50);
    await page.reload();
    await screen('Meeting reminder');
    await press('Escape');
    await screen('● Local time');
    await press('Space');
    await page.keyboard.type('settings');
    await press('Enter');
    await screen('Settings');
    await press('ArrowDown');
    assert.equal(await formatRow(),savedFormat);
    await press('Escape');
    await press('Escape');
    await page.keyboard.type('rescue');
    await press('Enter');
    await screen('Sound Rescue');
    await snap('modes');
    await press('Tab');
    await screen('Scores');
    await press('Escape');
    await press('Enter');
    await screen('Free Play');
    const ground = await frame();
    await page.keyboard.down('w');
    await page.waitForTimeout(700);
    await page.keyboard.up('w');
    await page.keyboard.down('a');
    await page.keyboard.down('Shift');
    await page.waitForTimeout(650);
    await page.keyboard.up('Shift');
    await page.keyboard.up('a');
    await page.keyboard.down('Space');
    await page.waitForTimeout(500);
    await snap('flight');
    await page.keyboard.up('Space');
    assert(ground!==await frame());
    await page.evaluate(()=>window.dispatchEvent(new Event('blur')));
    await screen('Paused');
    const paused = await frame();
    await page.waitForTimeout(300);
    assert(paused===await frame());
    await press('Enter');
    await screen('Free Play');
    await press('Escape');
    await press('Escape');
    await screen('● Local time');
    await press('Space');
    await screen('Menu');
    await page.keyboard.type('rescue');
    await press('Enter');
    await screen('Sound Rescue');
    await press('2');
    await press('Enter');
    await screen('Arcade');
    await page.keyboard.down('w');
    await page.waitForTimeout(500);
    await page.keyboard.up('w');
    await press('5');
    await press('v');
    await snap('arcade');
    await press('Escape');
    await screen('Paused');
    await press('Escape');
    await screen('● Local time');
    await press('Space');
    await screen('Menu');
    await press('ArrowRight');
    await press('ArrowRight');
    await press('Enter');
    await screen('Settings');
    await press('2');
    await press('ArrowRight'); // Seattle → Rotate Art
    await press('ArrowRight'); // Rotate Art → Photos
    const [chooser] = await Promise.all([page.waitForEvent('filechooser'),press('Enter')]);
    await chooser.setFiles('docs/previews/canyon.png');
    await press('Escape');
    await press('Escape');
    await screen('● Local time');
    await snap('photo');
    await press('p');
    await press('w');
    await press('6');
    await screen('Time preview');
    await press('0');
    await screen('● Local time');
    assert.deepEqual(errors,[]);
  } finally { await browser.close(); }
}
(async()=>{for(const engine of [chromium,webkit])await check(engine);})();
