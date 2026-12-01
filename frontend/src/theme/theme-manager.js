import {
    defaultThemeId,
    themes,
} from './theme-config';

export const STORAGE_KEY = 'currentTheme';

const LEGACY_STORAGE_KEY = 'watchtime-theme';
const DEFAULT_FONT = 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif';
const DARK_THEME_IDS = new Set([
    'midnight-cinema',
    'crimson-theater',
    'hogwarts-archive',
    'space-cinema',
    'gothic-archive',
]);

function isBrowser() {
    return typeof window !== 'undefined'
        && typeof document !== 'undefined';
}

function toKebabCase(value) {
    return value.replace(
        /[A-Z]/g,
        (letter) => `-${letter.toLowerCase()}`,
    );
}

function isValidThemeId(id) {
    return typeof id === 'string'
        && themes.some((theme) => theme.id === id);
}

function readStorage(key) {
    if (!isBrowser()) {
        return null;
    }

    try {
        return window.localStorage.getItem(key);
    } catch (error) {
        console.warn(`读取主题设置失败：${key}`, error);
        return null;
    }
}

function writeStorage(key, value) {
    if (!isBrowser()) {
        return;
    }

    try {
        window.localStorage.setItem(key, value);
    } catch (error) {
        console.warn(`保存主题设置失败：${key}`, error);
    }
}

export function getTheme(id) {
    if (isValidThemeId(id)) {
        return themes.find((theme) => theme.id === id);
    }

    return themes.find((theme) => theme.id === defaultThemeId)
        || themes[0];
}

export function getSavedThemeId() {
    const savedThemeId = readStorage(STORAGE_KEY);

    if (isValidThemeId(savedThemeId)) {
        return savedThemeId;
    }

    const legacyTheme = readStorage(LEGACY_STORAGE_KEY);

    if (
        legacyTheme === 'dark'
        && isValidThemeId('midnight-cinema')
    ) {
        return 'midnight-cinema';
    }

    return defaultThemeId;
}

function applyColorVariables(root, colors = {}) {
    Object.entries(colors).forEach(([key, value]) => {
        if (value === null || value === undefined) {
            return;
        }

        root.style.setProperty(
            `--theme-${toKebabCase(key)}`,
            String(value),
        );
    });
}

function applyThemeVariables(root, theme) {
    const typography = theme.typography || {};

    root.style.setProperty(
        '--theme-radius',
        theme.borderRadius || '12px',
    );

    root.style.setProperty(
        '--theme-radius-lg',
        theme.radiusLarge || '16px',
    );

    root.style.setProperty(
        '--theme-shadow',
        theme.shadow || '0 2px 12px rgba(0, 0, 0, 0.04)',
    );

    root.style.setProperty(
        '--theme-shadow-hover',
        theme.shadowHover || '0 6px 24px rgba(0, 0, 0, 0.07)',
    );

    root.style.setProperty(
        '--theme-font-heading',
        typography.heading || DEFAULT_FONT,
    );

    root.style.setProperty(
        '--theme-font-body',
        typography.body || DEFAULT_FONT,
    );
}

function applyDataAttributes(root, theme) {
    const components = theme.components || {};
    const materials = theme.materials || {};
    const animationConfig = theme.animationConfig || {};
    const atmosphere = theme.atmosphere || {};

    root.dataset.theme = theme.id;
    root.dataset.texture = theme.texture || 'none';
    root.dataset.cardStyle = components.cardStyle || 'default';
    root.dataset.buttonStyle = components.buttonStyle || 'standard';
    root.dataset.modalStyle = components.modalStyle || 'default';
    root.dataset.inputStyle = components.inputStyle || 'default';
    root.dataset.backgroundTexture = (
        materials.backgroundTexture
        || theme.texture
        || 'none'
    );
    root.dataset.cardTexture = materials.cardTexture || 'none';
    root.dataset.borderStyle = materials.borderStyle || 'soft';
    root.dataset.surfaceEffect = materials.surfaceEffect || 'none';
    root.dataset.atmosphere = atmosphere.particles || 'none';
    root.dataset.animation = (
        animationConfig.pageTransition
        || theme.animation
        || 'gentle'
    );
}

function applyColorScheme(root, theme) {
    root.style.colorScheme = theme.colorScheme || (
        DARK_THEME_IDS.has(theme.id)
            ? 'dark'
            : 'light'
    );
}

export function applyTheme(id) {
    const theme = getTheme(id);

    if (!isBrowser()) {
        return theme;
    }

    const root = document.documentElement;

    applyColorVariables(root, theme.colors);
    applyThemeVariables(root, theme);
    applyDataAttributes(root, theme);
    applyColorScheme(root, theme);

    writeStorage(STORAGE_KEY, theme.id);

    return theme;
}

export function initTheme() {
    return applyTheme(getSavedThemeId());
}