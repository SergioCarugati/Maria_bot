import { ExternalLink, Star } from 'lucide-react';
import { useAppStore } from '@/store/useAppStore';
import { uid } from '@/lib/id';

export function PortalesPage() {
  const { portals, savePortal, deletePortal } = useAppStore();

  return <section className="space-y-4">
    <button className="rounded-xl bg-slate-900 px-3 py-2 text-sm text-white" onClick={() => savePortal({ id: uid(), name: 'Portal personalizado', url: 'https://', icon: 'Link', favorite: false, builtIn: false, order: portals.length + 1 })}>Agregar portal</button>
    <div className="grid gap-3 md:grid-cols-2">{portals.map((p) => (
      <div className="card" key={p.id}>
        <div className="flex items-center justify-between"><strong>{p.name}</strong><button onClick={() => savePortal({ ...p, favorite: !p.favorite })}><Star size={16} className={p.favorite ? 'fill-amber-400 text-amber-400' : ''} /></button></div>
        <p className="text-sm text-slate-500">{p.url}</p>
        <div className="mt-3 flex gap-2 text-xs">
          <button className="rounded bg-slate-100 px-2 py-1" onClick={() => window.open(p.url, '_blank')}><ExternalLink size={12} className="inline"/> Abrir</button>
          {!p.builtIn && <button className="rounded bg-rose-100 px-2 py-1" onClick={() => deletePortal(p.id)}>Eliminar</button>}
        </div>
      </div>
    ))}</div>
  </section>;
}
