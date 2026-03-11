import { subDays, addDays } from 'date-fns';
import type { AppSettings, CalendarEvent, CaseFile, Draft, PortalLink } from '@/types/models';

const now = new Date().toISOString();

export const mockCases: CaseFile[] = [
  {
    id: 'c1', caratula: 'Gómez c/ Seguros del Sur s/ daños', numero: 'LP-10234-2025', jurisdiccion: 'PBA', fuero: 'Civil', juzgado: 'Juzgado Civil N°4 La Plata', cliente: 'María Gómez', contraparte: 'Seguros del Sur', estado: 'activo', fecha_inicio: subDays(new Date(), 120).toISOString(), proximo_vencimiento: addDays(new Date(), 5).toISOString(), observaciones: 'Pericia pendiente.', etiquetas: ['daños','seguro'], prioridad: 'alta', favorito: true, creado_en: now, actualizado_en: now
  },
  {
    id: 'c2', caratula: 'Pérez s/ sucesión ab-intestato', numero: 'CABA-8844-2024', jurisdiccion: 'CABA', fuero: 'Civil', juzgado: 'Juzgado N°12 CABA', cliente: 'Lucía Pérez', contraparte: 'N/A', estado: 'en_espera', fecha_inicio: subDays(new Date(), 260).toISOString(), proximo_vencimiento: addDays(new Date(), 14).toISOString(), observaciones: 'Esperando oficio.', etiquetas: ['sucesión'], prioridad: 'media', favorito: false, creado_en: now, actualizado_en: now
  }
];

export const mockEvents: CalendarEvent[] = [
  { id: 'e1', titulo: 'Vencimiento traslado', fecha: addDays(new Date(), 5).toISOString(), detalle: 'Presentar contestación', expedienteId: 'c1' },
  { id: 'e2', titulo: 'Audiencia preliminar', fecha: addDays(new Date(), 10).toISOString(), detalle: 'Sala 2 - CABA' }
];

export const mockPortals: PortalLink[] = [
  { id: 'p1', name: 'MEV SCBA', url: 'https://mev.scba.gov.ar', icon: 'Scale', favorite: true, builtIn: true, order: 1 },
  { id: 'p2', name: 'PyNE SCBA', url: 'https://pynescba.scba.gov.ar', icon: 'Bell', favorite: false, builtIn: true, order: 2 },
  { id: 'p3', name: 'PJN', url: 'https://www.pjn.gov.ar', icon: 'Landmark', favorite: false, builtIn: true, order: 3 },
  { id: 'p4', name: 'ARCA/AFIP', url: 'https://www.afip.gob.ar', icon: 'FileBadge2', favorite: false, builtIn: true, order: 4 },
  { id: 'p5', name: 'Firma digital', url: 'https://firmadigital.gob.ar', icon: 'PenSquare', favorite: true, builtIn: true, order: 5 }
];

export const defaultSettings: AppSettings = {
  theme: 'light',
  uiScale: 'normal',
  studioName: 'Estudio LexOS',
  professionalName: 'Abogado/a',
  preferredEditorFont: 'Arial',
  quickAccess: ['dashboard', 'expedientes', 'calendario']
};

export const mockDrafts: Draft[] = [
  { id: 'd1', title: 'Escrito simple', content: '<p>Señor Juez:</p><p>...</p>', updatedAt: now }
];
