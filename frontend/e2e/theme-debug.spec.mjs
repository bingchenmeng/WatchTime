import { test, expect } from '@playwright/test'

test('theme runtime debug', async ({ page }) => {
  page.on('console', message => console.log(`[browser:${message.type()}] ${message.text()}`))
  page.on('pageerror', error => console.log(`[pageerror] ${error.message}`))
  await page.goto('/', { waitUntil: 'commit', timeout: 120000 })
  await page.evaluate(() => localStorage.setItem('currentTheme', 'hogwarts-archive'))
  await page.goto('/#/settings', { waitUntil: 'commit', timeout: 120000 })
  await page.waitForTimeout(1500)
  const settingsResult = await page.evaluate(() => ({ route: location.hash, href: location.href, theme: document.documentElement.dataset.theme, cardStyle: document.documentElement.dataset.cardStyle, cards: document.querySelectorAll('.theme-card').length, scrolls: document.querySelectorAll('.scroll-modal').length, body: document.body.innerText.slice(0, 160) }))
  await page.goto('/#/', { waitUntil: 'commit', timeout: 120000 })
  await page.waitForTimeout(1500)
  const result = await page.evaluate(() => ({
    route: location.hash,
    href: location.href,
    theme: document.documentElement.dataset.theme,
    cardStyle: document.documentElement.dataset.cardStyle,
    cards: document.querySelectorAll('.theme-card').length,
    scrolls: document.querySelectorAll('.scroll-modal').length,
    body: document.body.innerText.slice(0, 160)
  }))
  console.log('settings', JSON.stringify(settingsResult, null, 2))
  console.log('home', JSON.stringify(result, null, 2))
  await page.screenshot({ path: 'screenshots/debug-settings.png', fullPage: true })
  expect(settingsResult.route).toBe('#/settings')
  expect(settingsResult.theme).toBe('hogwarts-archive')
  expect(settingsResult.cardStyle).toBe('book')
  expect(result.route).toBe('#/')
  expect(result.cards).toBeGreaterThan(0)
})
