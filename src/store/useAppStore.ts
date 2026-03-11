import { create } from 'zustand';
import type { AppSettings, CalendarEvent, CaseFile, Draft, PortalLink, AiHistoryItem } from '@/types/models';
import { aiRepo, casesRepo, draftsRepo, eventsRepo, portalsRepo, settingsRepo } from '@/repositories';

interface AppState {
  cases: CaseFile[];
  events: CalendarEvent[];
  portals: PortalLink[];
  drafts: Draft[];
  settings: AppSettings;
  aiHistory: AiHistoryItem[];
  refresh: () => void;
  saveCase: (item: CaseFile) => void;
  deleteCase: (id: string) => void;
  saveEvent: (item: CalendarEvent) => void;
  savePortal: (item: PortalLink) => void;
  deletePortal: (id: string) => void;
  saveDraft: (item: Draft) => void;
  saveSettings: (item: AppSettings) => void;
}

const readState = () => ({
  cases: casesRepo.all(),
  events: eventsRepo.all(),
  portals: portalsRepo.all().sort((a, b) => a.order - b.order),
  drafts: draftsRepo.all(),
  settings: settingsRepo.get(),
  aiHistory: aiRepo.all().sort((a, b) => b.createdAt.localeCompare(a.createdAt))
});

export const useAppStore = create<AppState>((set) => ({
  ...readState(),
  refresh: () => set(readState()),
  saveCase: (item) => { casesRepo.upsert(item); set(readState()); },
  deleteCase: (id) => { casesRepo.remove(id); set(readState()); },
  saveEvent: (item) => { eventsRepo.upsert(item); set(readState()); },
  savePortal: (item) => { portalsRepo.upsert(item); set(readState()); },
  deletePortal: (id) => { portalsRepo.remove(id); set(readState()); },
  saveDraft: (item) => { draftsRepo.upsert(item); set(readState()); },
  saveSettings: (item) => { settingsRepo.save(item); set(readState()); }
}));
