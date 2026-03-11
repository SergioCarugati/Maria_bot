import { format } from 'date-fns';
import { useAppStore } from '@/store/useAppStore';
import { uid } from '@/lib/id';

export function CalendarioPage() {
  const { events, saveEvent } = useAppStore();
  return <section className="space-y-3">
    <button className="rounded-xl bg-slate-900 px-3 py-2 text-sm text-white" onClick={() => saveEvent({ id: uid(), titulo: 'Nuevo evento', fecha: new Date().toISOString(), detalle: 'Detalle' })}>Crear evento</button>
    <div className="grid gap-3 md:grid-cols-2">{events.map((e)=><article key={e.id} className="card"><h4 className="font-medium">{e.titulo}</h4><p className="text-sm">{format(new Date(e.fecha),'dd/MM/yyyy')}</p><p className="text-xs text-slate-500">{e.detalle}</p></article>)}</div>
  </section>;
}
