import { Outlet, NavLink } from 'react-router-dom';
import {
  LayoutDashboard,
  Globe,
  FolderOpen,
  FileEdit,
  CalendarDays,
  Calculator,
  Bot,
  ShieldCheck,
  Wifi,
  Settings,
  Menu,
  Search,
  Scale,
} from 'lucide-react';
import { useAppStore } from '../store/useAppStore';

const navItems = [
  { to: '/', icon: LayoutDashboard, label: 'Dashboard' },
  { to: '/portales', icon: Globe, label: 'Portales' },
  { to: '/expedientes', icon: FolderOpen, label: 'Expedientes' },
  { to: '/editor', icon: FileEdit, label: 'Editor' },
  { to: '/calendario', icon: CalendarDays, label: 'Calendario' },
  { to: '/calculadora', icon: Calculator, label: 'Calculadora' },
  { to: '/asistente', icon: Bot, label: 'Asistente IA' },
  { to: '/firma', icon: ShieldCheck, label: 'Firma Digital' },
  { to: '/conectividad', icon: Wifi, label: 'Conectividad' },
  { to: '/ajustes', icon: Settings, label: 'Ajustes' },
];

export default function Shell() {
  const { settings, searchQuery, setSearchQuery, sidebarOpen, toggleSidebar } =
    useAppStore();

  const scaleClass =
    settings.escala === 'compacta'
      ? 'scale-compacta'
      : settings.escala === 'amplia'
        ? 'scale-amplia'
        : 'scale-normal';

  return (
    <div
      className={`flex h-screen overflow-hidden ${scaleClass} ${settings.tema === 'oscuro' ? 'dark' : ''}`}
    >
      {/* Sidebar */}
      <aside
        className={`${sidebarOpen ? 'w-60' : 'w-0 -ml-60'} transition-all duration-300 bg-slate-900 text-white flex flex-col flex-shrink-0`}
      >
        <div className="flex items-center gap-2 px-4 py-5 border-b border-slate-700">
          <Scale className="w-7 h-7 text-blue-400" />
          <span className="text-xl font-bold tracking-wide">LexOS</span>
        </div>
        <nav className="flex-1 overflow-y-auto py-2">
          {navItems.map((item) => (
            <NavLink
              key={item.to}
              to={item.to}
              className={({ isActive }) =>
                `flex items-center gap-3 px-4 py-2.5 text-sm transition-colors ${
                  isActive
                    ? 'bg-slate-700 text-white border-l-4 border-blue-400'
                    : 'text-slate-300 hover:bg-slate-800 hover:text-white border-l-4 border-transparent'
                }`
              }
            >
              <item.icon className="w-5 h-5" />
              <span>{item.label}</span>
            </NavLink>
          ))}
        </nav>
        <div className="px-4 py-3 border-t border-slate-700 text-xs text-slate-400">
          LexOS v1.0
        </div>
      </aside>

      {/* Main */}
      <div className="flex-1 flex flex-col overflow-hidden">
        {/* Header */}
        <header className="h-14 bg-white dark:bg-slate-800 border-b border-slate-200 dark:border-slate-700 flex items-center px-4 gap-4 flex-shrink-0">
          <button
            onClick={toggleSidebar}
            className="p-1.5 rounded hover:bg-slate-100 dark:hover:bg-slate-700"
          >
            <Menu className="w-5 h-5" />
          </button>
          <div className="flex-1 relative max-w-md">
            <Search className="w-4 h-4 absolute left-3 top-1/2 -translate-y-1/2 text-slate-400" />
            <input
              type="text"
              placeholder="Buscar..."
              value={searchQuery}
              onChange={(e) => setSearchQuery(e.target.value)}
              className="w-full pl-9 pr-3 py-1.5 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700 focus:outline-none focus:ring-2 focus:ring-blue-400"
            />
          </div>
          <div className="text-sm text-slate-600 dark:text-slate-300">
            {settings.nombreProfesional}
          </div>
        </header>

        {/* Content */}
        <main className="flex-1 overflow-y-auto p-6 bg-slate-100 dark:bg-slate-900">
          <Outlet />
        </main>
      </div>
    </div>
  );
}
