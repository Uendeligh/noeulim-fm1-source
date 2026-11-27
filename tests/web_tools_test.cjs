// SPDX-License-Identifier: GPL-3.0-only
// Optional browser smoke test: run with Playwright installed and the generated site running.
const {chromium} = require("playwright");
const assert = require("node:assert/strict");
const url = process.env.SITE_URL || "http://127.0.0.1:8776";
(async () => {
  const browser = await chromium.launch({executablePath: process.env.CHROME_PATH});
  try {
    const page = await browser.newPage();
    await page.addInitScript(() => {
      Object.defineProperty(navigator,"requestMIDIAccess",{value:async () => ({outputs:new Map()})});
    });
    await page.goto(url + "/");
    assert.equal(await page.locator("html").getAttribute("lang"), "en");
    assert.equal(await page.locator(".collection, a[href='#scenes']").count(), 0);
    for (const name of ["Snowfield","Aurora","Mountain Rain","Spring Willows","Bamboo Grove","Sunset Sea"]) {
      await page.waitForFunction(name => document.querySelector("#scene-name").textContent === name, name);
    }
    await page.getByRole("button",{name:"Pause motion"}).click();
    const still = () => page.locator("#showreel").evaluate(canvas => canvas.toDataURL());
    const paused = await still();
    await page.waitForTimeout(150);
    assert.equal(await still(), paused);
    await page.locator(".chapter-links a[href='#sound']").click();
    await page.locator(".lcd-mat img").evaluate(img => img.decode());
    await page.locator("audio").evaluate(audio => audio.play());
    await page.waitForFunction(() => parseFloat(document.querySelector(".waveform span").style.left) > 0);
    await page.locator("audio").evaluate(audio => audio.pause());
    for (const screen of ["track", "effects", "sea"]) {
      await page.locator('[data-screen="' + screen + '"]').evaluate(el => el.scrollIntoView({block:"center"}));
      await page.waitForFunction(name => document.querySelector(".device-screen").src.endsWith(name + ".png"), screen);
    }
    for (const route of ["guide", "emu", "install"]) {
      await page.goto(url + "/" + route + "/");
      assert.equal(await page.locator("html").getAttribute("lang"), "en");
      if (route === "guide") {
        for (const image of await page.locator(".guide-plates img").all()) await image.evaluate(img => img.decode());
        assert.equal(await page.locator(".guide-plates").count(), 3);
      }
      assert.equal(await page.locator("footer.colophon").count(), 1);
      await page.getByRole("link",{name:"한국어",exact:true}).click();
      assert.equal(await page.locator("html").getAttribute("lang"), "ko");
      await page.goto(url + "/" + route + "/");
      await page.waitForURL("**/index.ko.html");
      await page.getByRole("link",{name:"English",exact:true}).click();
    }
    await page.emulateMedia({reducedMotion:"reduce"});
    await page.goto(url + "/");
    assert(await page.getByRole("button",{name:"Play motion"}).isVisible());
    await page.getByRole("link",{name:"한국어",exact:true}).click();
    const menu = page.getByRole("navigation", {name:"사이트 메뉴"});
    assert.equal(await menu.getByRole("link").count(), 4);
    assert.equal(await page.locator("#scene-name").textContent(), "노을 바다");
    await page.getByRole("button",{name:"움직임 재생"}).click();
    await page.waitForFunction(() => document.querySelector("#scene-name").textContent === "설원");
    await menu.getByRole("link", {name:"사용법"}).click();
    await menu.getByRole("link", {name:"에뮬레이터"}).click();
    await page.click("#go");
    await page.waitForFunction(() => document.getElementById("start").hidden);
    await menu.getByRole("link", {name:"설치"}).click();
    await page.waitForFunction(() => !document.getElementById("go").disabled);
    await page.route("**/*.fwsc", async route => {
      const response = await route.fetch(), bytes = Buffer.from(await response.body());
      bytes[bytes.length-1] ^= 1;
      await route.fulfill({response,body:bytes});
    });
    await page.reload();
    await page.waitForFunction(() => document.getElementById("alert").textContent.trim().length > 0);
    assert(await page.locator("#go").isDisabled());
    console.log("Site navigation, emulator and installer checks passed");
  } finally { await browser.close(); }
})().catch(err => {console.error(err); process.exitCode=1;});
