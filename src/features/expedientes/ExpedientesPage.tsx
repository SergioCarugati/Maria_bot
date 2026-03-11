import { z } from 'zod';
import { useForm } from 'react-hook-form';
import { zodResolver } from '@hookform/resolvers/zod';
import { useMemo, useState } from 'react';
import { useAppStore } from '@/store/useAppStore';
import { uid } from '@/lib/id';

const schema = z.object({ caratula: z.string().min(5), numero: z.string().min(4), jurisdiccion: z.enum(['PBA','CABA','Nacion']) });

export function ExpedientesPage() {
  const { cases, saveCase, deleteCase } = useAppStore();
  const [search, setSearch] = useState('');
  const { register, handleSubmit, reset } = useForm<z.infer<typeof schema>>({ resolver: zodResolver(schema), defaultValues: { jurisdiccion: 'PBA' } });

  const filtered = useMemo(() => cases.filter((c) => [c.caratula, c.numero, c.cliente].join(' ').toLowerCase().includes(search.toLowerCase())), [cases, search]);

  return <section className="space-y-4">
    <form className="card grid gap-2 md:grid-cols-4" onSubmit={handleSubmit((data) => {
      const now = new Date().toISOString();
      saveCase({ id: uid(), ...data, fuero: 'Civil', juzgado: 'A definir', cliente: 'Cliente', contraparte: 'Contraparte', estado: 'activo', fecha_inicio: now, proximo_vencimiento: now, observaciones: '', etiquetas: [], prioridad: 'media', favorito: false, creado_en: now, actualizado_en: now });
      reset();
    })}>
      <input className="input" placeholder="Carátula" {...register('caratula')} />
      <input className="input" placeholder="Número" {...register('numero')} />
      <select className="input" {...register('jurisdiccion')}><option>PBA</option><option>CABA</option><option>Nacion</option></select>
      <button className="rounded-xl bg-slate-900 px-3 py-2 text-white">Guardar</button>
    </form>
    <input className="input" placeholder="Buscar expediente..." value={search} onChange={(e) => setSearch(e.target.value)} />
    <div className="space-y-2">{filtered.map((c)=><article key={c.id} className="card flex items-center justify-between"><div><h4 className="font-medium">{c.caratula}</h4><p className="text-xs text-slate-500">{c.numero} · {c.jurisdiccion} · {c.prioridad}</p></div><button className="text-xs text-rose-500" onClick={()=>deleteCase(c.id)}>Baja</button></article>)}</div>
  </section>;
}
