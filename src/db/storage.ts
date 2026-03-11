import Database from '@tauri-apps/plugin-sql';
import schemaSql from '@/db/sql/schema.sql?raw';

const mem = new Map<string, string>();

const isTauriRuntime = () => typeof window !== 'undefined' && '__TAURI_INTERNALS__' in window;

export async function initSqliteSchema() {
  if (!isTauriRuntime()) return false;

  try {
    const db = await Database.load('sqlite:lexos.db');
    const statements = schemaSql
      .split(';')
      .map((s) => s.trim())
      .filter(Boolean);

    for (const statement of statements) {
      await db.execute(`${statement};`);
    }

    return true;
  } catch {
    return false;
  }
}

export const storage = {
  get<T>(key: string, fallback: T): T {
    const raw = localStorage.getItem(key) ?? mem.get(key);
    if (!raw) return fallback;
    try {
      return JSON.parse(raw) as T;
    } catch {
      return fallback;
    }
  },
  set<T>(key: string, value: T) {
    const raw = JSON.stringify(value);
    mem.set(key, raw);
    localStorage.setItem(key, raw);
  }
};
