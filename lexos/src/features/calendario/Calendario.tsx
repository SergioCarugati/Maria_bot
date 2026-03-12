import { useState } from 'react';
import { CalendarDays, Plus, X } from 'lucide-react';
import { useForm } from 'react-hook-form';
import { zodResolver } from '@hookform/resolvers/zod';
import { z } from 'zod';
import { format, parseISO } from 'date-fns';
import { es } from 'date-fns/locale';
import { eventosRepo, expedientesRepo } from '../../repositories';
import type { Evento } from '../../types/models';

const eventoSchema = z.object({
  titulo: z.string().min(1, 'El titulo es obligatorio'),
  fecha: z.string().min(1, 'La fecha es obligatoria'),
  detalle: z.string(),
  expedienteId: z.string(),
});

type FormData = z.infer<typeof eventoSchema>;

export default function Calendario() {
  const [eventos, setEventos] = useState<Evento[]>(() => eventosRepo.getAll());
  const [showForm, setShowForm] = useState(false);
  const expedientes = expedientesRepo.getAll();

  const {
    register,
    handleSubmit,
    reset,
    formState: { errors },
  } = useForm<FormData>({
    resolver: zodResolver(eventoSchema),
    defaultValues: { detalle: '', expedienteId: '' },
  });

  const refresh = () => setEventos(eventosRepo.getAll());

  const onSubmit = (data: FormData) => {
    const nuevo: Evento = {
      id: `ev_${Date.now()}`,
      titulo: data.titulo,
      fecha: data.fecha,
      detalle: data.detalle,
      expedienteId: data.expedienteId || undefined,
    };
    eventosRepo.create(nuevo);
    reset();
    setShowForm(false);
    refresh();
  };

  const removeEvento = (id: string) => {
    eventosRepo.remove(id);
    refresh();
  };

  const sorted = [...eventos].sort((a, b) => a.fecha.localeCompare(b.fecha));

  const getExpedienteLabel = (id?: string) => {
    if (!id) return null;
    const exp = expedientes.find((e) => e.id === id);
    return exp ? exp.caratula : null;
  };

  return (
    <div className="space-y-6">
      <div className="flex items-center justify-between">
        <h1 className="text-2xl font-bold flex items-center gap-2">
          <CalendarDays className="w-6 h-6 text-amber-500" />
          Calendario / Plazos
        </h1>
        <button
          onClick={() => setShowForm(!showForm)}
          className="flex items-center gap-2 px-4 py-2 bg-amber-600 text-white rounded-lg text-sm hover:bg-amber-700 transition-colors"
        >
          {showForm ? <X className="w-4 h-4" /> : <Plus className="w-4 h-4" />}
          {showForm ? 'Cancelar' : 'Nuevo evento'}
        </button>
      </div>

      {showForm && (
        <form
          onSubmit={handleSubmit(onSubmit)}
          className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5 space-y-4"
        >
          <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Titulo
              </label>
              <input
                {...register('titulo')}
                placeholder="Vencimiento, audiencia..."
                className="input-field"
              />
              {errors.titulo && (
                <p className="text-xs text-red-500 mt-1">{errors.titulo.message}</p>
              )}
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Fecha
              </label>
              <input type="date" {...register('fecha')} className="input-field" />
              {errors.fecha && (
                <p className="text-xs text-red-500 mt-1">{errors.fecha.message}</p>
              )}
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Detalle
              </label>
              <input
                {...register('detalle')}
                placeholder="Detalles adicionales..."
                className="input-field"
              />
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Expediente asociado
              </label>
              <select {...register('expedienteId')} className="input-field">
                <option value="">Sin asociar</option>
                {expedientes.map((exp) => (
                  <option key={exp.id} value={exp.id}>
                    {exp.caratula}
                  </option>
                ))}
              </select>
            </div>
          </div>
          <button
            type="submit"
            className="px-6 py-2 bg-amber-600 text-white rounded-lg text-sm hover:bg-amber-700"
          >
            Guardar evento
          </button>
        </form>
      )}

      <div className="space-y-3">
        {sorted.length === 0 ? (
          <p className="text-sm text-slate-500 text-center py-8">Sin eventos cargados.</p>
        ) : (
          sorted.map((ev) => {
            const expLabel = getExpedienteLabel(ev.expedienteId);
            return (
              <div
                key={ev.id}
                className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-4 flex items-start justify-between gap-4"
              >
                <div className="flex gap-4 items-start">
                  <div className="text-center bg-amber-50 dark:bg-amber-900/30 rounded-lg p-2 min-w-[60px]">
                    <div className="text-lg font-bold text-amber-600">
                      {format(parseISO(ev.fecha), 'd')}
                    </div>
                    <div className="text-xs text-amber-500 uppercase">
                      {format(parseISO(ev.fecha), 'MMM', { locale: es })}
                    </div>
                  </div>
                  <div>
                    <h3 className="font-semibold text-sm">{ev.titulo}</h3>
                    {ev.detalle && (
                      <p className="text-xs text-slate-500 mt-1">{ev.detalle}</p>
                    )}
                    {expLabel && (
                      <p className="text-xs text-blue-500 mt-1">
                        Expediente: {expLabel}
                      </p>
                    )}
                  </div>
                </div>
                <button
                  onClick={() => removeEvento(ev.id)}
                  className="p-1.5 rounded hover:bg-red-100 dark:hover:bg-red-900 text-red-500 flex-shrink-0"
                >
                  <X className="w-4 h-4" />
                </button>
              </div>
            );
          })
        )}
      </div>
    </div>
  );
}
