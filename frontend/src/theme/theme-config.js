/**
 * WatchTime 主题配置
 *
 * 每个主题包含：
 *
 * - colors：颜色系统
 * - typography：标题和正文
 * - materials：背景和表面材质
 * - components：组件视觉风格
 * - animation：动画配置
 * - atmosphere：背景氛围和粒子
 */

const defaultTypography = {
  heading: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
  body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
};

const defaultThemeOptions = {
  borderRadius: '12px',
  radiusLarge: '16px',
  shadow: '0 2px 12px rgba(0, 0, 0, 0.04)',
  shadowHover: '0 6px 24px rgba(0, 0, 0, 0.07)',
  animation: 'gentle',
  specialEffects: [],
  colorScheme: 'light',
};

/**
 * 创建颜色配置。
 */
function createColors({
  background,
  surface,
  primary,
  primaryHover = primary,
  primaryLight,
  secondary,
  accent,
  text,
  textSecondary,
  textTertiary,
  border,
  borderLight,
  success = '#5C7C5A',
  danger = '#C06B6B',
  onPrimary = '#FFFFFF',
  inputFocus = primary,
  cover = surface,
  overlay = 'rgba(0, 0, 0, 0.35)',
}) {
  return {
    background,
    surface,
    primary,
    primaryHover,
    primaryLight: primaryLight || `${primary}22`,
    secondary,
    accent,
    text,
    textSecondary,
    textTertiary,
    border,
    borderLight,
    success,
    danger,
    onPrimary,
    inputFocus,
    cover,
    overlay,
  };
}

/**
 * 创建主题对象。
 */
function createTheme(options) {
  return {
    ...defaultThemeOptions,
    typography: {
      ...defaultTypography,
      ...(options.typography || {}),
    },
    specialEffects: [],
    ...options,
  };
}

export const themes = [
  createTheme({
    id: 'moss-forest',
    name: '苔藓森林',
    icon: '🌲',
    description: '自然、安静，适合长期记录观影记忆。',

    colors: createColors({
      background: '#F6F5F2',
      surface: '#FFFCF7',
      primary: '#5C7C5A',
      primaryHover: '#6F8F68',
      primaryLight: 'rgba(92, 124, 90, 0.12)',
      secondary: '#8A7659',
      accent: '#A68A64',
      text: '#2F312E',
      textSecondary: '#6B6B66',
      textTertiary: '#9C9A93',
      border: '#E6E3DB',
      borderLight: '#EFECE5',
      cover: '#E8E5DB',
    }),

    typography: {
      heading: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '12px',
    radiusLarge: '16px',
    shadow: '0 2px 12px rgba(65, 75, 55, 0.06)',
    shadowHover: '0 8px 24px rgba(65, 75, 55, 0.11)',

    texture: 'paper',
    cardStyle: 'journal',
    animation: 'gentle',
    specialEffects: [],
    materials: {
      backgroundTexture: 'paper',
      cardTexture: 'paper',
      borderStyle: 'soft',
      surfaceEffect: 'fiber',
    },
    components: {
      cardStyle: 'journal',
      buttonStyle: 'standard',
      modalStyle: 'default',
      inputStyle: 'paper',
    },
    animationConfig: {
      pageTransition: 'gentle',
      hoverEffect: 'lift',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'leaf-dust',
      particleCount: 4,
      backgroundEffect: 'paper-light',
      ambientEffect: 'forest-light',
    },
  }),

  createTheme({
    id: 'midnight-cinema',
    name: '午夜影院',
    icon: '🌌',
    description: '像凌晨进入一家只属于你的私人电影院。',

    colors: createColors({
      background: '#0D101B',
      surface: '#171A2A',
      primary: '#7C8CFF',
      primaryHover: '#9AA7FF',
      primaryLight: 'rgba(124, 140, 255, 0.16)',
      secondary: '#9B91C9',
      accent: '#E0B86A',
      text: '#F1F0FA',
      textSecondary: '#AAAAC1',
      textTertiary: '#8589A8',
      border: '#2A2E48',
      borderLight: '#22263C',
      success: '#72C7A4',
      danger: '#E47D89',
      onPrimary: '#101326',
      cover: '#242A4A',
      overlay: 'rgba(0, 0, 0, 0.68)',
    }),

    typography: {
      heading: '"Avenir Next", Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '10px',
    radiusLarge: '14px',
    shadow: '0 8px 28px rgba(0, 0, 0, 0.30)',
    shadowHover: '0 0 26px rgba(124, 140, 255, 0.22)',

    texture: 'cinema',
    cardStyle: 'ticket',
    animation: 'glow',
    specialEffects: ['glow'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'cinema',
      cardTexture: 'film-case',
      borderStyle: 'light',
      surfaceEffect: 'glow',
    },
    components: {
      cardStyle: 'ticket',
      buttonStyle: 'glow',
      modalStyle: 'default',
      inputStyle: 'dark',
    },
    animationConfig: {
      pageTransition: 'fade',
      hoverEffect: 'projector',
      loadingEffect: 'scan',
    },
    atmosphere: {
      particles: 'film-grain',
      particleCount: 3,
      backgroundEffect: 'cinema-light',
      ambientEffect: 'projector',
    },
  }),

  createTheme({
    id: 'vintage-film',
    name: '复古胶片',
    icon: '📼',
    description: '像打开旧电影院管理员的收藏柜。',

    colors: createColors({
      background: '#EEE1C7',
      surface: '#FFF4D9',
      primary: '#A7512A',
      primaryHover: '#C06435',
      primaryLight: 'rgba(167, 81, 42, 0.13)',
      secondary: '#79553B',
      accent: '#D09A45',
      text: '#39271E',
      textSecondary: '#765B49',
      textTertiary: '#A68D78',
      border: '#D8BD91',
      borderLight: '#E6CFAB',
      success: '#66805C',
      danger: '#A8564F',
      onPrimary: '#FFF8E7',
      cover: '#D9B77D',
      overlay: 'rgba(52, 31, 18, 0.44)',
    }),

    typography: {
      heading: 'Georgia, "Songti SC", "STSong", "Noto Serif CJK SC", serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '6px',
    radiusLarge: '8px',
    shadow: '3px 4px 0 rgba(91, 59, 35, 0.10)',
    shadowHover: '5px 7px 0 rgba(91, 59, 35, 0.16)',

    texture: 'grain',
    cardStyle: 'film',
    animation: 'warm',
    specialEffects: ['grain'],

    materials: {
      backgroundTexture: 'grain',
      cardTexture: 'photo',
      borderStyle: 'film',
      surfaceEffect: 'warm',
    },
    components: {
      cardStyle: 'film',
      buttonStyle: 'film',
      modalStyle: 'default',
      inputStyle: 'paper',
    },
    animationConfig: {
      pageTransition: 'warm',
      hoverEffect: 'photo-lift',
      loadingEffect: 'flicker',
    },
    atmosphere: {
      particles: 'grain',
      particleCount: 2,
      backgroundEffect: 'film-light',
      ambientEffect: 'lamp',
    },
  }),

  createTheme({
    id: 'polar-screen',
    name: '极地银幕',
    icon: '❄️',
    description: '未来科技公司的私人媒体中心。',

    colors: createColors({
      background: '#EDF3F7',
      surface: 'rgba(255, 255, 255, 0.76)',
      primary: '#2686A7',
      primaryHover: '#39A6C6',
      primaryLight: 'rgba(38, 134, 167, 0.12)',
      secondary: '#5F7C8A',
      accent: '#6EC5DB',
      text: '#17313C',
      textSecondary: '#54707B',
      textTertiary: '#718C96',
      border: 'rgba(107, 161, 177, 0.32)',
      borderLight: 'rgba(107, 161, 177, 0.18)',
      success: '#4B9B7D',
      danger: '#C45F6B',
      cover: '#D4E8EE',
      overlay: 'rgba(18, 48, 61, 0.28)',
    }),

    typography: {
      heading: '"Avenir Next", Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '14px',
    radiusLarge: '18px',
    shadow: '0 8px 28px rgba(44, 105, 123, 0.10)',
    shadowHover: '0 12px 34px rgba(44, 105, 123, 0.17)',

    texture: 'glass',
    cardStyle: 'glass',
    animation: 'float',
    specialEffects: ['glass'],

    materials: {
      backgroundTexture: 'glass',
      cardTexture: 'glass',
      borderStyle: 'ice',
      surfaceEffect: 'frost',
    },
    components: {
      cardStyle: 'glass',
      buttonStyle: 'glass',
      modalStyle: 'default',
      inputStyle: 'glass',
    },
    animationConfig: {
      pageTransition: 'float',
      hoverEffect: 'frost',
      loadingEffect: 'shimmer',
    },
    atmosphere: {
      particles: 'ice',
      particleCount: 3,
      backgroundEffect: 'glass-light',
      ambientEffect: 'aurora',
    },
  }),

  createTheme({
    id: 'sakura-diary',
    name: '樱花物语',
    icon: '🌸',
    description: '一本记录青春电影的温柔手账。',

    colors: createColors({
      background: '#FFF5F2',
      surface: '#FFFDFC',
      primary: '#C87882',
      primaryHover: '#D98E98',
      primaryLight: 'rgba(200, 120, 130, 0.14)',
      secondary: '#9C7774',
      accent: '#E7A9A3',
      text: '#4A3437',
      textSecondary: '#826568',
      textTertiary: '#A98C91',
      border: '#F0D8D6',
      borderLight: '#F7E7E4',
      success: '#789A7B',
      danger: '#C86D73',
      cover: '#F5D6D2',
      overlay: 'rgba(74, 40, 47, 0.28)',
    }),

    typography: {
      heading: '"Songti SC", "STSong", Georgia, serif',
      body: '"PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '18px',
    radiusLarge: '24px',
    shadow: '0 5px 18px rgba(170, 105, 113, 0.10)',
    shadowHover: '0 9px 28px rgba(170, 105, 113, 0.16)',

    texture: 'diary',
    cardStyle: 'soft',
    animation: 'gentle',
    specialEffects: ['petal'],

    materials: {
      backgroundTexture: 'diary',
      cardTexture: 'paper',
      borderStyle: 'soft',
      surfaceEffect: 'pink-paper',
    },
    components: {
      cardStyle: 'diary',
      buttonStyle: 'soft',
      modalStyle: 'default',
      inputStyle: 'paper',
    },
    animationConfig: {
      pageTransition: 'gentle',
      hoverEffect: 'soft-lift',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'petal',
      particleCount: 5,
      backgroundEffect: 'diary-light',
      ambientEffect: 'spring',
    },
  }),

  createTheme({
    id: 'crimson-theater',
    name: '暗红剧院',
    icon: '🔥',
    description: '拥有一间私人放映厅的高级感。',

    colors: createColors({
      background: '#160E10',
      surface: '#251519',
      primary: '#A33D49',
      primaryHover: '#C04C59',
      primaryLight: 'rgba(163, 61, 73, 0.18)',
      secondary: '#AF7770',
      accent: '#D9A957',
      text: '#F6E9D9',
      textSecondary: '#C8A8A1',
      textTertiary: '#A08080',
      border: '#4A252D',
      borderLight: '#351D23',
      success: '#78A67D',
      danger: '#DF7178',
      onPrimary: '#FFF4E2',
      cover: '#552832',
      overlay: 'rgba(0, 0, 0, 0.68)',
    }),

    typography: {
      heading: '"Baskerville", Georgia, "Songti SC", serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '4px',
    radiusLarge: '8px',
    shadow: '0 10px 30px rgba(0, 0, 0, 0.34)',
    shadowHover: '0 0 26px rgba(217, 169, 87, 0.16)',

    texture: 'velvet',
    cardStyle: 'theater',
    animation: 'curtain',
    specialEffects: ['gold-border'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'velvet',
      cardTexture: 'ticket',
      borderStyle: 'gold',
      surfaceEffect: 'curtain',
    },
    components: {
      cardStyle: 'theater',
      buttonStyle: 'theater',
      modalStyle: 'default',
      inputStyle: 'dark',
    },
    animationConfig: {
      pageTransition: 'curtain',
      hoverEffect: 'gold',
      loadingEffect: 'curtain',
    },
    atmosphere: {
      particles: 'dust',
      particleCount: 3,
      backgroundEffect: 'theater-light',
      ambientEffect: 'spotlight',
    },
  }),

  createTheme({
    id: 'hogwarts-archive',
    name: '霍格沃茨魔法档案',
    icon: '🪄',
    description: '把每一段观看记忆封存进魔法档案。',

    colors: createColors({
      background: '#17100d',
      surface: '#241812',
      primary: '#3f5d4a',
      primaryHover: '#52765d',
      primaryLight: 'rgba(63, 93, 74, 0.20)',
      secondary: '#5a3d78',
      accent: '#c79a4a',
      text: '#e8d5ae',
      textSecondary: '#cdbb96',
      textTertiary: '#9c8a6d',
      border: '#6a5236',
      borderLight: '#4a392a',
      success: '#6f9a63',
      danger: '#a86050',
      onPrimary: '#fff3d6',
      cover: '#4a3524',
      overlay: 'rgba(18, 11, 8, 0.66)',
    }),

    typography: {
      heading: '"Palatino Linotype", "Noto Serif SC", "Songti SC", Georgia, serif',
      body: '"Noto Serif SC", "Songti SC", "Palatino Linotype", Georgia, serif',
    },

    borderRadius: '8px',
    radiusLarge: '10px',
    shadow: '0 7px 22px rgba(12, 7, 3, 0.30)',
    shadowHover: '0 0 22px rgba(196, 154, 80, 0.16)',

    texture: 'parchment',
    cardStyle: 'book',
    animation: 'magic',
    specialEffects: ['gold-border', 'particles'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'parchment',
      cardTexture: 'parchment',
      borderStyle: 'gold',
      surfaceEffect: 'paper',
    },
    components: {
      cardStyle: 'book',
      buttonStyle: 'spell',
      modalStyle: 'scroll',
      inputStyle: 'parchment',
    },
    animationConfig: {
      pageTransition: 'page-turn',
      hoverEffect: 'magic',
      loadingEffect: 'ink',
    },
    atmosphere: {
      particles: 'magic-dust',
      particleCount: 24,
      backgroundEffect: 'parchment-light',
      ambientEffect: 'candlelight',
    },
  }),

  createTheme({
    id: 'space-cinema',
    name: '星际放映站',
    icon: '🚀',
    description: '飞船里的私人影视数据库。',

    colors: createColors({
      background: '#090D19',
      surface: '#111B2D',
      primary: '#38B9E8',
      primaryHover: '#68D2F4',
      primaryLight: 'rgba(56, 185, 232, 0.15)',
      secondary: '#8B82D0',
      accent: '#C86DFF',
      text: '#E9F6FF',
      textSecondary: '#9DB8CA',
      textTertiary: '#7692A8',
      border: '#223A56',
      borderLight: '#1A2C43',
      success: '#55D3A3',
      danger: '#EF778D',
      onPrimary: '#07121A',
      cover: '#1A3552',
      overlay: 'rgba(0, 4, 15, 0.70)',
    }),

    typography: {
      heading: '"Rajdhani", "Avenir Next", Inter, sans-serif',
      body: 'Inter, "PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '3px',
    radiusLarge: '6px',
    shadow: '0 8px 26px rgba(0, 0, 0, 0.35)',
    shadowHover: '0 0 26px rgba(56, 185, 232, 0.20)',

    texture: 'grid',
    cardStyle: 'hud',
    animation: 'scan',
    specialEffects: ['grid', 'glow'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'grid',
      cardTexture: 'hud',
      borderStyle: 'hud',
      surfaceEffect: 'glow',
    },
    components: {
      cardStyle: 'hud',
      buttonStyle: 'hud',
      modalStyle: 'default',
      inputStyle: 'hud',
    },
    animationConfig: {
      pageTransition: 'scan',
      hoverEffect: 'glow',
      loadingEffect: 'scan',
    },
    atmosphere: {
      particles: 'stars',
      particleCount: 12,
      backgroundEffect: 'nebula',
      ambientEffect: 'starfield',
    },
  }),

  createTheme({
    id: 'gothic-archive',
    name: '哥特图书馆',
    icon: '🕯️',
    description: '百年前的秘密电影档案室。',

    colors: createColors({
      background: '#171514',
      surface: '#24201E',
      primary: '#8F6E3F',
      primaryHover: '#B08A50',
      primaryLight: 'rgba(143, 110, 63, 0.18)',
      secondary: '#876D67',
      accent: '#C49B55',
      text: '#E8DED0',
      textSecondary: '#B9AAA0',
      textTertiary: '#92837A',
      border: '#423832',
      borderLight: '#312A26',
      success: '#718B68',
      danger: '#A96060',
      onPrimary: '#FFF5DE',
      cover: '#3C3028',
      overlay: 'rgba(0, 0, 0, 0.68)',
    }),

    typography: {
      heading: '"Baskerville", "Songti SC", Georgia, serif',
      body: '"PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '3px',
    radiusLarge: '5px',
    shadow: '0 7px 24px rgba(0, 0, 0, 0.38)',
    shadowHover: '0 10px 28px rgba(196, 155, 85, 0.14)',

    texture: 'wood',
    cardStyle: 'archive',
    animation: 'slow',
    specialEffects: ['candlelight'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'wood',
      cardTexture: 'archive',
      borderStyle: 'dark-gold',
      surfaceEffect: 'leather',
    },
    components: {
      cardStyle: 'archive',
      buttonStyle: 'archive',
      modalStyle: 'default',
      inputStyle: 'dark',
    },
    animationConfig: {
      pageTransition: 'slow',
      hoverEffect: 'seal',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'dust',
      particleCount: 4,
      backgroundEffect: 'library',
      ambientEffect: 'candlelight',
    },
  }),

  createTheme({
    id: 'coastal-memory',
    name: '海岸夏日',
    icon: '🏝️',
    description: '像在海边写下每一部看过的电影。',

    colors: createColors({
      background: '#F5EAD7',
      surface: '#FFF9ED',
      primary: '#398E9C',
      primaryHover: '#51AAB6',
      primaryLight: 'rgba(57, 142, 156, 0.13)',
      secondary: '#6C946F',
      accent: '#E0A452',
      text: '#24424A',
      textSecondary: '#61777A',
      textTertiary: '#849596',
      border: '#D9D7C5',
      borderLight: '#E9E4D2',
      success: '#62976C',
      danger: '#C26B62',
      cover: '#C9E1D8',
      overlay: 'rgba(18, 59, 66, 0.32)',
    }),

    typography: {
      heading: '"STKaiti", "KaiTi", "Songti SC", serif',
      body: '"PingFang SC", "Microsoft YaHei", sans-serif',
    },

    borderRadius: '12px',
    radiusLarge: '18px',
    shadow: '0 5px 18px rgba(48, 92, 93, 0.09)',
    shadowHover: '0 9px 26px rgba(48, 92, 93, 0.14)',

    texture: 'sunlit',
    cardStyle: 'travel',
    animation: 'gentle',
    specialEffects: ['sun-dust'],

    materials: {
      backgroundTexture: 'sunlit',
      cardTexture: 'travel',
      borderStyle: 'soft',
      surfaceEffect: 'linen',
    },
    components: {
      cardStyle: 'travel',
      buttonStyle: 'coastal',
      modalStyle: 'default',
      inputStyle: 'paper',
    },
    animationConfig: {
      pageTransition: 'gentle',
      hoverEffect: 'wave',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'sun-dust',
      particleCount: 4,
      backgroundEffect: 'coast-light',
      ambientEffect: 'sunshine',
    },
  }),

  createTheme({
    id: 'celadon-gilt',
    name: '青瓷鎏金',
    icon: '🏺',
    description: '东方青瓷的温润釉色与鎏金描边，像一件珍藏的瓷器。',

    colors: createColors({
      background: '#0b1f24',
      surface: '#16343a',
      primary: '#3f7d7a',
      primaryHover: '#52908c',
      primaryLight: 'rgba(63, 125, 122, 0.18)',
      secondary: '#b0553c',
      accent: '#d4a94e',
      text: '#eef4ea',
      textSecondary: '#c3d2ca',
      textTertiary: '#8aa49c',
      border: '#2c4a4e',
      borderLight: '#234043',
      success: '#6f9a72',
      danger: '#c0685a',
      onPrimary: '#fff8e8',
      cover: '#1e3f43',
      overlay: 'rgba(6, 18, 20, 0.68)',
    }),

    typography: {
      heading: '"STKaiti", "KaiTi", "Noto Serif SC", "Songti SC", "STSong", serif',
      body: '"PingFang SC", "Microsoft YaHei", "Noto Sans SC", sans-serif',
    },

    borderRadius: '10px',
    radiusLarge: '14px',
    shadow: '0 6px 20px rgba(4, 16, 18, 0.4)',
    shadowHover: '0 12px 30px rgba(4, 16, 18, 0.5)',

    texture: 'porcelain',
    cardStyle: 'porcelain',
    animation: 'gentle',
    specialEffects: ['glaze-glow'],
    colorScheme: 'dark',

    materials: {
      backgroundTexture: 'porcelain',
      cardTexture: 'porcelain',
      borderStyle: 'gold',
      surfaceEffect: 'glaze',
    },
    components: {
      cardStyle: 'porcelain',
      buttonStyle: 'porcelain',
      modalStyle: 'porcelain',
      inputStyle: 'dark',
    },
    animationConfig: {
      pageTransition: 'gentle',
      hoverEffect: 'glow',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'gold-dust',
      particleCount: 6,
      backgroundEffect: 'celadon',
      ambientEffect: 'celadon-glow',
    },
  }),

  createTheme({
    id: 'maid-whale',
    name: '云鲸纸面',
    icon: '🐋',
    description: '海洋蓝与象牙纸面，像一本摊开的海洋日记。',

    colors: createColors({
      background: '#faf7ee',
      surface: '#fcf9f0',
      primary: '#5aa7d8',
      primaryHover: '#4899cb',
      primaryLight: 'rgba(90, 167, 216, 0.16)',
      secondary: '#315d78',
      accent: '#7fb9d0',
      text: '#243746',
      textSecondary: '#486170',
      textTertiary: '#718692',
      border: '#c3d3da',
      borderLight: '#dde8ec',
      success: '#6f9a72',
      danger: '#c0685a',
      onPrimary: '#fffef9',
      cover: '#eaf0ed',
      overlay: 'rgba(36, 55, 70, 0.35)',
    }),

    typography: {
      heading: '"LXGW WenKai Screen", "STKaiti", "KaiTi", "Noto Serif SC", "Songti SC", serif',
      body: '"LXGW WenKai Screen", "Microsoft YaHei UI", "PingFang SC", "Microsoft YaHei", "SimSun", sans-serif',
    },

    borderRadius: '14px',
    radiusLarge: '18px',
    shadow: '1px 2px 0 rgba(92, 110, 113, 0.14), 2px 5px 12px rgba(55, 75, 83, 0.10)',
    shadowHover: '1px 3px 0 rgba(92, 110, 113, 0.16), 3px 9px 20px rgba(55, 75, 83, 0.14)',

    texture: 'ocean-paper',
    cardStyle: 'paper',
    animation: 'gentle',
    specialEffects: ['paper-grain', 'watercolor-edge'],
    colorScheme: 'light',

    materials: {
      backgroundTexture: 'ocean-paper',
      cardTexture: 'paper',
      borderStyle: 'ink',
      surfaceEffect: 'watercolor',
    },
    components: {
      cardStyle: 'paper',
      buttonStyle: 'paper',
      modalStyle: 'paper',
      inputStyle: 'light',
    },
    animationConfig: {
      pageTransition: 'gentle',
      hoverEffect: 'lift',
      loadingEffect: 'fade',
    },
    atmosphere: {
      particles: 'bubbles',
      particleCount: 8,
      backgroundEffect: 'ocean',
      ambientEffect: 'watercolor',
    },
  }),
];

export const defaultThemeId = 'moss-forest';