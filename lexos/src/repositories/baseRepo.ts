import { LocalStorage } from '../db/storage';

export class LocalRepository<T extends { id: string }> {
  private key: string;
  private defaults: T[];

  constructor(key: string, defaults: T[]) {
    this.key = key;
    this.defaults = defaults;
  }

  getAll(): T[] {
    return LocalStorage.get<T[]>(this.key, this.defaults);
  }

  getById(id: string): T | undefined {
    return this.getAll().find((item) => item.id === id);
  }

  create(item: T): void {
    const items = this.getAll();
    items.push(item);
    LocalStorage.set(this.key, items);
  }

  update(id: string, partial: Partial<T>): void {
    const items = this.getAll().map((item) =>
      item.id === id ? { ...item, ...partial } : item
    );
    LocalStorage.set(this.key, items);
  }

  remove(id: string): void {
    const items = this.getAll().filter((item) => item.id !== id);
    LocalStorage.set(this.key, items);
  }

  replaceAll(items: T[]): void {
    LocalStorage.set(this.key, items);
  }
}
