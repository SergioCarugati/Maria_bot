import { format } from 'date-fns';
import { useAppStore } from '@/store/useAppStore';

export function DashboardPage() {
  const { cases, events, portals } = useAppStore();
  return (
    <section className="grid gap-4 md:grid-cols-2 xl:grid-cols-4">
      <article className="card"><h3 className="font-semibold">Accesos rápidos</h3><ul className="mt-2 text-sm">{portals.slice(0,4).map((p)=><li key={p.id}>{p.name}</li>)}</ul></article>
      <article className="card"><h3 className="font-semibold">Expedientes recientes</h3><ul className="mt-2 text-sm">{cases.slice(0,3).map((c)=><li key={c.id}>{c.caratula}</li>)}</ul></article>
      <article className="card"><h3 className="font-semibold">Próximos vencimientos</h3><ul className="mt-2 text-sm">{events.slice(0,3).map((e)=><li key={e.id}>{e.titulo} · {format(new Date(e.fecha),'dd/MM')}</li>)}</ul></article>
      <article className="card"><h3 className="font-semibold">Estado de conexión</h3><p className="mt-2 text-sm">{navigator.onLine ? 'Online' : 'Offline'}</p><textarea className="input mt-3" placeholder="Notas rápidas" /></article>
    </section>
  );
}
