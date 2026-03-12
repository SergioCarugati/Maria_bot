import { LocalRepository } from './baseRepo';
import type { Expediente, Portal, Evento, Documento, ConsultaIA, Escrito } from '../types/models';
import { expedientesMock, portalesMock, eventosMock, documentosMock } from '../db/mocks';

export const expedientesRepo = new LocalRepository<Expediente>('lexos_expedientes', expedientesMock);
export const portalesRepo = new LocalRepository<Portal>('lexos_portales', portalesMock);
export const eventosRepo = new LocalRepository<Evento>('lexos_eventos', eventosMock);
export const documentosRepo = new LocalRepository<Documento>('lexos_documentos', documentosMock);
export const consultasRepo = new LocalRepository<ConsultaIA>('lexos_consultas', []);
export const escritosRepo = new LocalRepository<Escrito>('lexos_escritos', []);
