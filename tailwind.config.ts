import type { Config } from 'tailwindcss';

export default {
  darkMode: ['class'],
  content: ['./index.html', './src/**/*.{ts,tsx}'],
  theme: {
    extend: {
      colors: {
        brand: {
          DEFAULT: '#0f172a',
          muted: '#334155',
          accent: '#475569'
        }
      },
      boxShadow: {
        panel: '0 10px 30px -18px rgba(15, 23, 42, 0.45)'
      }
    }
  },
  plugins: []
} satisfies Config;
