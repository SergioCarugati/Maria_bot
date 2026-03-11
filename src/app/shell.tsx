import { NavLink, Outlet } from 'react-router-dom';
import { Search } from 'lucide-react';
import { useAppStore } from '@/store/useAppStore';
import { clsx } from 'clsx';

const items = ['dashboard','portales','expedientes','editor','calendario','calculadora','asistente-ia','firma-digital','conectividad','ajustes'];

export function AppLayout() {
  const settings = useAppStore((s) => s.settings);

  return (
    <div className={clsx('grid min-h-screen grid-cols-[240px_1fr]', settings.theme === 'dark' && 'dark bg-slate-900 text-slate-100')}>
      <aside className="border-r border-slate-200 bg-white/80 p-4 dark:bg-slate-800">
        <h1 className="mb-6 text-xl font-semibold">LexOS</h1>
        <nav className="space-y-1">
          {items.map((item) => (
            <NavLink key={item} to={`/app/${item}`} className={({isActive}) => clsx('block rounded-lg px-3 py-2 text-sm capitalize', isActive ? 'bg-slate-900 text-white':'hover:bg-slate-100 dark:hover:bg-slate-700')}>
              {item.replace('-', ' ')}
            </NavLink>
          ))}
        </nav>
      </aside>
      <main className="p-5">
        <header className="mb-4 flex items-center justify-between rounded-2xl border border-slate-200 bg-white p-3 dark:bg-slate-800">
          <div className="flex items-center gap-2 text-slate-500"><Search size={16}/> Búsqueda global</div>
          <div className="text-sm">{settings.professionalName}</div>
        </header>
        <Outlet />
      </main>
    </div>
  );
}
