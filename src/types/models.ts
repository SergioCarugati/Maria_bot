export type Priority = 'baja' | 'media' | 'alta';
export type CaseStatus = 'activo' | 'en_espera' | 'cerrado';

export interface CaseFile {
  id: string;
  caratula: string;
  numero: string;
  jurisdiccion: 'PBA' | 'CABA' | 'Nacion';
  fuero: string;
  juzgado: string;
  cliente: string;
  contraparte: string;
  estado: CaseStatus;
  fecha_inicio: string;
  proximo_vencimiento: string;
  observaciones: string;
  etiquetas: string[];
  prioridad: Priority;
  favorito: boolean;
  creado_en: string;
  actualizado_en: string;
}

export interface CalendarEvent {
  id: string;
  titulo: string;
  fecha: string;
  detalle: string;
  expedienteId?: string;
}

export interface PortalLink {
  id: string;
  name: string;
  url: string;
  icon: string;
  favorite: boolean;
  builtIn: boolean;
  order: number;
}

export interface AppSettings {
  theme: 'light' | 'dark';
  uiScale: 'compacta' | 'normal' | 'amplia';
  studioName: string;
  professionalName: string;
  preferredEditorFont: 'Arial' | 'Times New Roman' | 'Calibri' | 'Garamond';
  quickAccess: string[];
}

export interface AiHistoryItem {
  id: string;
  provider: 'ChatGPT' | 'Claude' | 'Gemini' | 'Local LLM';
  prompt: string;
  response: string;
  createdAt: string;
}

export interface Draft {
  id: string;
  title: string;
  content: string;
  updatedAt: string;
}
