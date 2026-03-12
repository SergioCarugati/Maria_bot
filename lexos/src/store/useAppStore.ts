import { create } from 'zustand';
import type { Settings } from '../types/models';
import { LocalStorage } from '../db/storage';

const defaultSettings: Settings = {
  tema: 'claro',
  escala: 'normal',
  nombreEstudio: 'Estudio Juridico',
  nombreProfesional: 'Dr. Abogado',
  fuenteEditor: 'Arial',
};

interface AppState {
  settings: Settings;
  searchQuery: string;
  setSearchQuery: (q: string) => void;
  updateSettings: (partial: Partial<Settings>) => void;
  sidebarOpen: boolean;
  toggleSidebar: () => void;
}

export const useAppStore = create<AppState>((set) => ({
  settings: LocalStorage.get<Settings>('lexos_settings', defaultSettings),
  searchQuery: '',
  sidebarOpen: true,
  setSearchQuery: (q) => set({ searchQuery: q }),
  updateSettings: (partial) =>
    set((state) => {
      const next = { ...state.settings, ...partial };
      LocalStorage.set('lexos_settings', next);
      return { settings: next };
    }),
  toggleSidebar: () => set((s) => ({ sidebarOpen: !s.sidebarOpen })),
}));
