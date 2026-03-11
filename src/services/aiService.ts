import { formatISO } from 'date-fns';
import { aiRepo } from '@/repositories';
import { uid } from '@/lib/id';
import type { AiHistoryItem } from '@/types/models';

export type AiProvider = AiHistoryItem['provider'];

export interface AiAdapter {
  run(prompt: string, action: 'redactar' | 'resumir' | 'corregir' | 'tareas'): Promise<string>;
}

class MockAdapter implements AiAdapter {
  constructor(private provider: AiProvider) {}
  async run(prompt: string, action: 'redactar' | 'resumir' | 'corregir' | 'tareas') {
    return `[${this.provider} / modo mock] Acción: ${action}.\nResultado preliminar para: ${prompt.slice(0, 120)}`;
  }
}

export const aiFactory = (provider: AiProvider): AiAdapter => new MockAdapter(provider);

export async function executeAi(provider: AiProvider, prompt: string, action: 'redactar' | 'resumir' | 'corregir' | 'tareas') {
  const response = await aiFactory(provider).run(prompt, action);
  const item: AiHistoryItem = { id: uid(), provider, prompt, response, createdAt: formatISO(new Date()) };
  aiRepo.upsert(item);
  return response;
}
