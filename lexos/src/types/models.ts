export type Jurisdiccion = 'PBA' | 'CABA' | 'Nacion';
export type Fuero = 'Civil' | 'Comercial' | 'Penal' | 'Laboral' | 'Contencioso Administrativo' | 'Familia' | 'Otro';
export type EstadoExpediente = 'En tramite' | 'Paralizado' | 'En sentencia' | 'Finalizado';
export type Prioridad = 'Alta' | 'Media' | 'Baja';

export interface Expediente {
  id: string;
  caratula: string;
  numero: string;
  jurisdiccion: Jurisdiccion;
  fuero: Fuero;
  juzgado: string;
  cliente: string;
  contraparte: string;
  estado: EstadoExpediente;
  fechaInicio: string;
  fechaActualizacion: string;
  prioridad: Prioridad;
  etiquetas: string[];
}

export interface Portal {
  id: string;
  nombre: string;
  url: string;
  descripcion: string;
  favorito: boolean;
  personalizado: boolean;
}

export interface Evento {
  id: string;
  titulo: string;
  fecha: string;
  detalle: string;
  expedienteId?: string;
}

export interface Escrito {
  id: string;
  titulo: string;
  contenido: string;
  fechaCreacion: string;
  fechaModificacion: string;
}

export interface ConsultaIA {
  id: string;
  proveedor: 'ChatGPT' | 'Claude' | 'Gemini' | 'Local LLM';
  accion: 'redactar' | 'resumir' | 'corregir_estilo' | 'extraer_tareas';
  entrada: string;
  respuesta: string;
  fecha: string;
}

export interface Documento {
  id: string;
  nombre: string;
  estado: 'borrador' | 'listo_para_firmar' | 'firmado';
  fechaCreacion: string;
  fechaFirma?: string;
}

export type UIScale = 'compacta' | 'normal' | 'amplia';
export type EditorFont = 'Arial' | 'Times New Roman' | 'Calibri' | 'Garamond';

export interface Settings {
  tema: 'claro' | 'oscuro';
  escala: UIScale;
  nombreEstudio: string;
  nombreProfesional: string;
  fuenteEditor: EditorFont;
}
