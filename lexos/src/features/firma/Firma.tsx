import { useState } from 'react';
import { ShieldCheck, FileCheck, FilePen, FileText, Info } from 'lucide-react';
import { documentosRepo } from '../../repositories';
import type { Documento } from '../../types/models';

export default function Firma() {
  const [documentos, setDocumentos] = useState<Documento[]>(() => documentosRepo.getAll());
  const refresh = () => setDocumentos(documentosRepo.getAll());

  const cambiarEstado = (id: string, nuevoEstado: Documento['estado']) => {
    const updates: Partial<Documento> = { estado: nuevoEstado };
    if (nuevoEstado === 'firmado') {
      updates.fechaFirma = new Date().toISOString().slice(0, 10);
    }
    documentosRepo.update(id, updates);
    refresh();
  };

  const estadoIcon = (estado: Documento['estado']) => {
    switch (estado) {
      case 'borrador':
        return <FileText className="w-5 h-5 text-slate-400" />;
      case 'listo_para_firmar':
        return <FilePen className="w-5 h-5 text-amber-500" />;
      case 'firmado':
        return <FileCheck className="w-5 h-5 text-green-500" />;
    }
  };

  const estadoLabel = (estado: Documento['estado']) => {
    switch (estado) {
      case 'borrador':
        return 'Borrador';
      case 'listo_para_firmar':
        return 'Listo para firmar';
      case 'firmado':
        return 'Firmado';
    }
  };

  const estadoBadgeColor = (estado: Documento['estado']) => {
    switch (estado) {
      case 'borrador':
        return 'bg-slate-100 text-slate-600 dark:bg-slate-700 dark:text-slate-300';
      case 'listo_para_firmar':
        return 'bg-amber-100 text-amber-700 dark:bg-amber-900 dark:text-amber-300';
      case 'firmado':
        return 'bg-green-100 text-green-700 dark:bg-green-900 dark:text-green-300';
    }
  };

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold flex items-center gap-2">
        <ShieldCheck className="w-6 h-6 text-indigo-500" />
        Firma Digital
      </h1>

      <div className="flex items-start gap-2 p-4 bg-blue-50 dark:bg-blue-900/20 rounded-lg border border-blue-200 dark:border-blue-800">
        <Info className="w-5 h-5 text-blue-500 flex-shrink-0 mt-0.5" />
        <div className="text-sm text-blue-700 dark:text-blue-300">
          <strong>Nota:</strong> Este modulo es una base para integracion futura con
          servicios de firma digital real. Actualmente permite gestionar el estado de
          los documentos de manera local.
        </div>
      </div>

      <div className="space-y-3">
        {documentos.length === 0 ? (
          <p className="text-sm text-slate-500 text-center py-8">
            Sin documentos cargados.
          </p>
        ) : (
          documentos.map((doc) => (
            <div
              key={doc.id}
              className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-4 flex items-center justify-between gap-4"
            >
              <div className="flex items-center gap-3 min-w-0">
                {estadoIcon(doc.estado)}
                <div className="min-w-0">
                  <h3 className="font-semibold text-sm truncate">{doc.nombre}</h3>
                  <div className="flex items-center gap-3 text-xs text-slate-500 mt-1">
                    <span>Creado: {doc.fechaCreacion}</span>
                    {doc.fechaFirma && <span>Firmado: {doc.fechaFirma}</span>}
                  </div>
                </div>
              </div>
              <div className="flex items-center gap-2 flex-shrink-0">
                <span
                  className={`text-xs px-2 py-1 rounded-full font-medium ${estadoBadgeColor(doc.estado)}`}
                >
                  {estadoLabel(doc.estado)}
                </span>
                {doc.estado === 'borrador' && (
                  <button
                    onClick={() => cambiarEstado(doc.id, 'listo_para_firmar')}
                    className="text-xs px-3 py-1.5 bg-amber-600 text-white rounded-lg hover:bg-amber-700"
                  >
                    Marcar listo
                  </button>
                )}
                {doc.estado === 'listo_para_firmar' && (
                  <button
                    onClick={() => cambiarEstado(doc.id, 'firmado')}
                    className="text-xs px-3 py-1.5 bg-green-600 text-white rounded-lg hover:bg-green-700"
                  >
                    Firmar
                  </button>
                )}
              </div>
            </div>
          ))
        )}
      </div>
    </div>
  );
}
