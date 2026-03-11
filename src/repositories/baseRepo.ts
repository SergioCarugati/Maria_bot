import { storage } from '@/db/storage';

export class LocalRepository<T extends { id: string }> {
  constructor(private key: string, private seed: T[]) {}

  all() { return storage.get<T[]>(this.key, this.seed); }
  upsert(item: T) {
    const list = this.all();
    const idx = list.findIndex((x) => x.id === item.id);
    if (idx >= 0) list[idx] = item; else list.push(item);
    storage.set(this.key, list);
  }
  remove(id: string) { storage.set(this.key, this.all().filter((x) => x.id !== id)); }
}
