import { test, expect } from '@playwright/test'

const theme = 'hogwarts-archive'

test('Hogwarts visual acceptance screenshots', async ({ page }) => {
  test.setTimeout(120000)
  await page.goto('http://127.0.0.1:5173/', { waitUntil: 'domcontentloaded', timeout: 120000 })
  await page.evaluate(id => localStorage.setItem('currentTheme', id), theme)
  await page.reload({ waitUntil: 'domcontentloaded', timeout: 120000 })
  await page.waitForTimeout(1200)

  const htmlState = async () => page.evaluate(() => ({
    href: location.href,
    route: location.hash,
    theme: document.documentElement.dataset.theme,
    cardStyle: document.documentElement.dataset.cardStyle,
    cards: document.querySelectorAll('.theme-card').length,
    scrolls: document.querySelectorAll('.scroll-modal').length
  }))

  await page.screenshot({ path: 'screenshots/home-hogwarts.png', fullPage: true })
  console.log('HOME', await htmlState())
  expect((await htmlState()).theme).toBe(theme)
  expect((await htmlState()).cardStyle).toBe('book')
  expect((await htmlState()).cards).toBeGreaterThan(0)

  const detailLink = page.locator('a[href*="/media/"]').first()
  const detailCount = await detailLink.count()
  if (!detailCount) throw new Error('没有找到可用作品详情链接，无法进行详情和弹窗截图')
  await detailLink.click()
  await page.waitForTimeout(1200)
  await page.screenshot({ path: 'screenshots/detail-hogwarts.png', fullPage: true })
  console.log('DETAIL', await htmlState())
  expect((await htmlState()).route).toMatch(/#\/media\//)
  expect(await page.locator('.theme-card').count()).toBeGreaterThan(0)

  const memoryButton = page.getByRole('button', { name: /写下我的回忆|编辑我的回忆/ }).first()
  await expect(memoryButton).toBeVisible({ timeout: 10000 })
  await memoryButton.click()
  await page.waitForTimeout(650)
  await page.screenshot({ path: 'screenshots/scroll-modal.png', fullPage: true })
  console.log('MODAL', await htmlState())
  expect(await page.locator('.scroll-modal').count()).toBe(1)
  await expect(page.locator('.scroll-modal-top')).toBeVisible()
  await expect(page.locator('.scroll-modal-bottom')).toBeVisible()

  await page.goto('http://127.0.0.1:5173/#/settings', { waitUntil: 'domcontentloaded', timeout: 120000 })
  await page.waitForTimeout(1000)
  await page.screenshot({ path: 'screenshots/settings-hogwarts.png', fullPage: true })
  console.log('SETTINGS', await htmlState())
  expect(await page.locator('.theme-settings').count()).toBe(1)
  expect(await page.locator('.theme-option').count()).toBeGreaterThanOrEqual(10)
  expect(await page.locator('.theme-current-badge').count()).toBe(1)
})
