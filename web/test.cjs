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
      console.log(engine.name(),name);
    };
    const frame = () => page.locator('canvas').evaluate(c => c.toDataURL());
    const snap = name => page.locator('canvas').screenshot({path:'build/'+engine.name()+'-'+name+'.png'});
    await page.goto(url);
    await screen('● Local time');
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
        await press('ArrowRight');
        await press('Tab');
        await press('Tab');
      }
      await press('Escape');
      await screen('Menu');
    }
    await press('Escape');
    await screen('● Local time');
    assert.equal(await page.locator('#format').evaluate(e=>e.selectedIndex),1);
    await page.reload();
    await screen('● Local time');
    assert.equal(await page.locator('#format').evaluate(e=>e.selectedIndex),1);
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
    await page.click('#rescue');
    await screen('Sound Rescue');
    await page.click('button[aria-label="2"]');
    await page.click('button[aria-label="Enter"]');
    await screen('Arcade');
    const lift = page.locator('button[aria-label="W"]');
    await lift.hover();
    await page.mouse.down();
    await page.waitForTimeout(500);
    await page.mouse.up();
    await press('5');
    await press('v');
    await snap('arcade');
    await page.click('button[aria-label="Escape"]');
    await screen('Paused');
    await page.click('button[aria-label="Escape"]');
    await screen('● Local time');
    await page.click('#menu');
    await screen('Menu');
    await page.click('button[aria-label="Escape"]');
    await screen('● Local time');
    await page.selectOption('#scene',{label:'Photo'});
    await page.setInputFiles('#photo','docs/previews/canyon.png');
    await page.waitForFunction(()=>document.activeElement.tagName==='CANVAS');
    await snap('photo');
    await page.selectOption('#scene',{label:'Seattle'});
    await press('6');
    await screen('Time preview');
    await press('0');
    await screen('● Local time');
    assert.deepEqual(errors,[]);
  } finally { await browser.close(); }
}
(async()=>{for(const engine of [chromium,webkit])await check(engine);})();
