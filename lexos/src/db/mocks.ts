import type { Expediente, Portal, Evento, Documento } from '../types/models';

export const portalesMock: Portal[] = [
  {
    id: 'p1',
    nombre: 'MEV SCBA',
    url: 'https://mev.scba.gov.ar',
    descripcion: 'Mesa de Entradas Virtual - Suprema Corte de Buenos Aires',
    favorito: true,
    personalizado: false,
  },
  {
    id: 'p2',
    nombre: 'PyNE SCBA',
    url: 'https://notificaciones.scba.gov.ar',
    descripcion: 'Portal de Notificaciones Electronicas - SCBA',
    favorito: false,
    personalizado: false,
  },
  {
    id: 'p3',
    nombre: 'PJN',
    url: 'https://www.pjn.gov.ar',
    descripcion: 'Poder Judicial de la Nacion',
    favorito: false,
    personalizado: false,
  },
  {
    id: 'p4',
    nombre: 'ARCA / AFIP',
    url: 'https://www.afip.gob.ar',
    descripcion: 'Administracion Federal de Ingresos Publicos',
    favorito: false,
    personalizado: false,
  },
  {
    id: 'p5',
    nombre: 'Firma Digital',
    url: 'https://firmadigital.jus.gob.ar',
    descripcion: 'Portal de Firma Digital del Ministerio de Justicia',
    favorito: false,
    personalizado: false,
  },
];

export const expedientesMock: Expediente[] = [
  {
    id: 'e1',
    caratula: 'Garcia, Juan c/ Lopez, Maria s/ Cobro de pesos',
    numero: '12345/2025',
    jurisdiccion: 'PBA',
    fuero: 'Civil',
    juzgado: 'Juzgado Civil y Comercial N1 La Plata',
    cliente: 'Juan Garcia',
    contraparte: 'Maria Lopez',
    estado: 'En tramite',
    fechaInicio: '2025-03-15',
    fechaActualizacion: '2026-03-01',
    prioridad: 'Alta',
    etiquetas: ['cobro', 'civil'],
  },
  {
    id: 'e2',
    caratula: 'Perez, Ana c/ Empresa XYZ S.A. s/ Despido',
    numero: '67890/2025',
    jurisdiccion: 'CABA',
    fuero: 'Laboral',
    juzgado: 'Juzgado Nacional del Trabajo N5',
    cliente: 'Ana Perez',
    contraparte: 'Empresa XYZ S.A.',
    estado: 'En tramite',
    fechaInicio: '2025-06-20',
    fechaActualizacion: '2026-02-15',
    prioridad: 'Media',
    etiquetas: ['laboral', 'despido'],
  },
  {
    id: 'e3',
    caratula: 'Rodriguez, Carlos s/ Sucesion',
    numero: '11223/2024',
    jurisdiccion: 'PBA',
    fuero: 'Familia',
    juzgado: 'Juzgado de Familia N3 Quilmes',
    cliente: 'Carlos Rodriguez',
    contraparte: '-',
    estado: 'En sentencia',
    fechaInicio: '2024-11-10',
    fechaActualizacion: '2026-01-20',
    prioridad: 'Baja',
    etiquetas: ['sucesion', 'familia'],
  },
];

export const eventosMock: Evento[] = [
  {
    id: 'ev1',
    titulo: 'Vencimiento contestacion demanda',
    fecha: '2026-03-20',
    detalle: 'Plazo para contestar demanda en autos Garcia c/ Lopez',
    expedienteId: 'e1',
  },
  {
    id: 'ev2',
    titulo: 'Audiencia preliminar',
    fecha: '2026-03-25',
    detalle: 'Audiencia del art. 360 CPCC en Perez c/ Empresa XYZ',
    expedienteId: 'e2',
  },
  {
    id: 'ev3',
    titulo: 'Presentar informe pericial',
    fecha: '2026-04-05',
    detalle: 'Acompanar pericia contable en causa Rodriguez',
    expedienteId: 'e3',
  },
];

export const documentosMock: Documento[] = [
  {
    id: 'd1',
    nombre: 'Contestacion de demanda - Garcia c/ Lopez',
    estado: 'borrador',
    fechaCreacion: '2026-03-01',
  },
  {
    id: 'd2',
    nombre: 'Poder especial - Ana Perez',
    estado: 'listo_para_firmar',
    fechaCreacion: '2026-02-20',
  },
  {
    id: 'd3',
    nombre: 'Escrito de inicio - Rodriguez sucesion',
    estado: 'firmado',
    fechaCreacion: '2024-11-10',
    fechaFirma: '2024-11-12',
  },
];
