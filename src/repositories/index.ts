import { mockCases, mockDrafts, mockEvents, mockPortals, defaultSettings } from '@/db/mocks';
import { LocalRepository } from './baseRepo';
import type { AiHistoryItem, AppSettings, CalendarEvent, CaseFile, Draft, PortalLink } from '@/types/models';
import { storage } from '@/db/storage';

export const casesRepo = new LocalRepository<CaseFile>('lexos_cases', mockCases);
export const eventsRepo = new LocalRepository<CalendarEvent>('lexos_events', mockEvents);
export const portalsRepo = new LocalRepository<PortalLink>('lexos_portals', mockPortals);
export const draftsRepo = new LocalRepository<Draft>('lexos_drafts', mockDrafts);
export const aiRepo = new LocalRepository<AiHistoryItem>('lexos_ai_history', []);

export const settingsRepo = {
  get: () => storage.get<AppSettings>('lexos_settings', defaultSettings),
  save: (value: AppSettings) => storage.set('lexos_settings', value)
};
