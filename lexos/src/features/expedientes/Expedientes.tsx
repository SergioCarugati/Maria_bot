import { useState } from 'react';
import { useForm } from 'react-hook-form';
import { zodResolver } from '@hookform/resolvers/zod';
import { z } from 'zod';
import { FolderOpen, Plus, Trash2, X, Search } from 'lucide-react';
import { expedientesRepo } from '../../repositories';
import type { Expediente } from '../../types/models';

const expedienteSchema = z.object({
  caratula: z.string().min(3, 'La caratula es obligatoria (min 3 caracteres)'),
  numero: z.string().min(1, 'El numero es obligatorio'),
  jurisdiccion: z.enum(['PBA', 'CABA', 'Nacion']),
  fuero: z.enum(['Civil', 'Comercial', 'Penal', 'Laboral', 'Contencioso Administrativo', 'Familia', 'Otro']),
  juzgado: z.string().min(1, 'El juzgado es obligatorio'),
  cliente: z.string().min(1, 'El cliente es obligatorio'),
  contraparte: z.string(),
  estado: z.enum(['En tramite', 'Paralizado', 'En sentencia', 'Finalizado']),
  prioridad: z.enum(['Alta', 'Media', 'Baja']),
  etiquetas: z.string(),
});

type FormData = z.infer<typeof expedienteSchema>;

export default function Expedientes() {
  const [expedientes, setExpedientes] = useState<Expediente[]>(() => expedientesRepo.getAll());
  const [showForm, setShowForm] = useState(false);
  const [busqueda, setBusqueda] = useState('');

  const {
    register,
    handleSubmit,
    reset,
    formState: { errors },
  } = useForm<FormData>({
    resolver: zodResolver(expedienteSchema),
    defaultValues: {
      jurisdiccion: 'PBA',
      fuero: 'Civil',
      estado: 'En tramite',
      prioridad: 'Media',
      contraparte: '',
      etiquetas: '',
    },
  });

  const refresh = () => setExpedientes(expedientesRepo.getAll());

  const onSubmit = (data: FormData) => {
    const hoy = new Date().toISOString().slice(0, 10);
    const nuevo: Expediente = {
      id: `e_${Date.now()}`,
      caratula: data.caratula,
      numero: data.numero,
      jurisdiccion: data.jurisdiccion,
      fuero: data.fuero,
      juzgado: data.juzgado,
      cliente: data.cliente,
      contraparte: data.contraparte || '-',
      estado: data.estado,
      fechaInicio: hoy,
      fechaActualizacion: hoy,
      prioridad: data.prioridad,
      etiquetas: data.etiquetas
        .split(',')
        .map((t) => t.trim())
        .filter(Boolean),
    };
    expedientesRepo.create(nuevo);
    reset();
    setShowForm(false);
    refresh();
  };

  const removeExpediente = (id: string) => {
    expedientesRepo.remove(id);
    refresh();
  };

  const filtered = expedientes.filter((e) => {
    if (!busqueda.trim()) return true;
    const q = busqueda.toLowerCase();
    return (
      e.caratula.toLowerCase().includes(q) ||
      e.numero.toLowerCase().includes(q) ||
      e.cliente.toLowerCase().includes(q) ||
      e.juzgado.toLowerCase().includes(q)
    );
  });

  const prioridadColor = (p: string) => {
    if (p === 'Alta') return 'bg-red-100 text-red-700 dark:bg-red-900 dark:text-red-300';
    if (p === 'Media') return 'bg-amber-100 text-amber-700 dark:bg-amber-900 dark:text-amber-300';
    return 'bg-green-100 text-green-700 dark:bg-green-900 dark:text-green-300';
  };

  return (
    <div className="space-y-6">
      <div className="flex items-center justify-between">
        <h1 className="text-2xl font-bold flex items-center gap-2">
          <FolderOpen className="w-6 h-6 text-emerald-500" />
          Expedientes
        </h1>
        <button
          onClick={() => setShowForm(!showForm)}
          className="flex items-center gap-2 px-4 py-2 bg-emerald-600 text-white rounded-lg text-sm hover:bg-emerald-700 transition-colors"
        >
          {showForm ? <X className="w-4 h-4" /> : <Plus className="w-4 h-4" />}
          {showForm ? 'Cancelar' : 'Nuevo expediente'}
        </button>
      </div>

      {/* Busqueda */}
      <div className="relative max-w-md">
        <Search className="w-4 h-4 absolute left-3 top-1/2 -translate-y-1/2 text-slate-400" />
        <input
          type="text"
          placeholder="Buscar por caratula, numero, cliente..."
          value={busqueda}
          onChange={(e) => setBusqueda(e.target.value)}
          className="w-full pl-9 pr-3 py-2 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-white dark:bg-slate-800 focus:outline-none focus:ring-2 focus:ring-emerald-400"
        />
      </div>

      {/* Formulario */}
      {showForm && (
        <form
          onSubmit={handleSubmit(onSubmit)}
          className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5 space-y-4"
        >
          <h3 className="font-semibold">Alta de expediente</h3>
          <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
            <Field label="Caratula" error={errors.caratula?.message}>
              <input {...register('caratula')} placeholder="Ej: Garcia c/ Lopez s/ cobro" className="input-field" />
            </Field>
            <Field label="Numero" error={errors.numero?.message}>
              <input {...register('numero')} placeholder="12345/2025" className="input-field" />
            </Field>
            <Field label="Jurisdiccion" error={errors.jurisdiccion?.message}>
              <select {...register('jurisdiccion')} className="input-field">
                <option value="PBA">PBA</option>
                <option value="CABA">CABA</option>
                <option value="Nacion">Nacion</option>
              </select>
            </Field>
            <Field label="Fuero" error={errors.fuero?.message}>
              <select {...register('fuero')} className="input-field">
                {['Civil', 'Comercial', 'Penal', 'Laboral', 'Contencioso Administrativo', 'Familia', 'Otro'].map((f) => (
                  <option key={f} value={f}>{f}</option>
                ))}
              </select>
            </Field>
            <Field label="Juzgado" error={errors.juzgado?.message}>
              <input {...register('juzgado')} placeholder="Juzgado Civil N1..." className="input-field" />
            </Field>
            <Field label="Cliente" error={errors.cliente?.message}>
              <input {...register('cliente')} placeholder="Nombre del cliente" className="input-field" />
            </Field>
            <Field label="Contraparte">
              <input {...register('contraparte')} placeholder="Nombre de la contraparte" className="input-field" />
            </Field>
            <Field label="Estado">
              <select {...register('estado')} className="input-field">
                {['En tramite', 'Paralizado', 'En sentencia', 'Finalizado'].map((e) => (
                  <option key={e} value={e}>{e}</option>
                ))}
              </select>
            </Field>
            <Field label="Prioridad">
              <select {...register('prioridad')} className="input-field">
                <option value="Alta">Alta</option>
                <option value="Media">Media</option>
                <option value="Baja">Baja</option>
              </select>
            </Field>
            <Field label="Etiquetas (separadas por coma)">
              <input {...register('etiquetas')} placeholder="civil, cobro" className="input-field" />
            </Field>
          </div>
          <button
            type="submit"
            className="px-6 py-2 bg-emerald-600 text-white rounded-lg text-sm hover:bg-emerald-700"
          >
            Guardar expediente
          </button>
        </form>
      )}

      {/* Lista */}
      <div className="space-y-3">
        {filtered.length === 0 ? (
          <p className="text-sm text-slate-500 text-center py-8">
            {busqueda ? 'No se encontraron expedientes.' : 'Sin expedientes cargados.'}
          </p>
        ) : (
          filtered.map((exp) => (
            <div
              key={exp.id}
              className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-4"
            >
              <div className="flex items-start justify-between gap-4">
                <div className="flex-1 min-w-0">
                  <h3 className="font-semibold text-sm truncate">{exp.caratula}</h3>
                  <div className="flex flex-wrap gap-x-4 gap-y-1 text-xs text-slate-500 mt-1">
                    <span>N {exp.numero}</span>
                    <span>{exp.jurisdiccion}</span>
                    <span>{exp.fuero}</span>
                    <span>{exp.juzgado}</span>
                  </div>
                  <div className="flex flex-wrap gap-x-4 gap-y-1 text-xs text-slate-500 mt-1">
                    <span>Cliente: {exp.cliente}</span>
                    <span>Contraparte: {exp.contraparte}</span>
                    <span>Estado: {exp.estado}</span>
                  </div>
                  <div className="flex items-center gap-2 mt-2">
                    <span className={`text-xs px-2 py-0.5 rounded-full font-medium ${prioridadColor(exp.prioridad)}`}>
                      {exp.prioridad}
                    </span>
                    {exp.etiquetas.map((tag) => (
                      <span
                        key={tag}
                        className="text-xs px-2 py-0.5 rounded-full bg-slate-100 dark:bg-slate-700 text-slate-600 dark:text-slate-300"
                      >
                        {tag}
                      </span>
                    ))}
                  </div>
                </div>
                <button
                  onClick={() => removeExpediente(exp.id)}
                  className="p-1.5 rounded hover:bg-red-100 dark:hover:bg-red-900 text-red-500 flex-shrink-0"
                >
                  <Trash2 className="w-4 h-4" />
                </button>
              </div>
            </div>
          ))
        )}
      </div>
    </div>
  );
}

function Field({
  label,
  error,
  children,
}: {
  label: string;
  error?: string;
  children: React.ReactNode;
}) {
  return (
    <div>
      <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
        {label}
      </label>
      {children}
      {error && <p className="text-xs text-red-500 mt-1">{error}</p>}
    </div>
  );
}
