import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import {
  FolderOpen,
  Globe,
  FileEdit,
  CalendarDays,
  Calculator,
  Bot,
  Clock,
  Wifi,
  WifiOff,
  StickyNote,
} from 'lucide-react';
import { expedientesRepo, eventosRepo } from '../../repositories';
import { LocalStorage } from '../../db/storage';
import { format, isPast, isFuture, parseISO } from 'date-fns';
import { es } from 'date-fns/locale';

const quickLinks = [
  { to: '/portales', icon: Globe, label: 'Portales', color: 'bg-blue-500' },
  { to: '/expedientes', icon: FolderOpen, label: 'Expedientes', color: 'bg-emerald-500' },
  { to: '/editor', icon: FileEdit, label: 'Editor', color: 'bg-violet-500' },
  { to: '/calendario', icon: CalendarDays, label: 'Calendario', color: 'bg-amber-500' },
  { to: '/calculadora', icon: Calculator, label: 'Calculadora', color: 'bg-rose-500' },
  { to: '/asistente', icon: Bot, label: 'Asistente IA', color: 'bg-cyan-500' },
];

export default function Dashboard() {
  const navigate = useNavigate();
  const expedientes = expedientesRepo.getAll();
  const eventos = eventosRepo.getAll();
  const [nota, setNota] = useState(() => LocalStorage.get<string>('lexos_nota_rapida', ''));
  const [online, setOnline] = useState(navigator.onLine);

  useState(() => {
    const onOnline = () => setOnline(true);
    const onOffline = () => setOnline(false);
    window.addEventListener('online', onOnline);
    window.addEventListener('offline', onOffline);
  });

  const saveNota = (v: string) => {
    setNota(v);
    LocalStorage.set('lexos_nota_rapida', v);
  };

  const recientes = [...expedientes]
    .sort((a, b) => b.fechaActualizacion.localeCompare(a.fechaActualizacion))
    .slice(0, 5);

  const proxVencimientos = eventos
    .filter((e) => {
      try {
        return isFuture(parseISO(e.fecha)) || !isPast(parseISO(e.fecha));
      } catch {
        return false;
      }
    })
    .sort((a, b) => a.fecha.localeCompare(b.fecha))
    .slice(0, 5);

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold">Dashboard</h1>

      {/* Accesos rapidos */}
      <div className="grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-6 gap-4">
        {quickLinks.map((link) => (
          <button
            key={link.to}
            onClick={() => navigate(link.to)}
            className="flex flex-col items-center gap-2 p-4 bg-white dark:bg-slate-800 rounded-xl shadow-sm hover:shadow-md transition-shadow border border-slate-200 dark:border-slate-700"
          >
            <div className={`p-3 rounded-lg ${link.color} text-white`}>
              <link.icon className="w-6 h-6" />
            </div>
            <span className="text-sm font-medium">{link.label}</span>
          </button>
        ))}
      </div>

      <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
        {/* Expedientes recientes */}
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5">
          <h2 className="text-lg font-semibold mb-3 flex items-center gap-2">
            <FolderOpen className="w-5 h-5 text-emerald-500" />
            Expedientes recientes
          </h2>
          {recientes.length === 0 ? (
            <p className="text-sm text-slate-500">Sin expedientes.</p>
          ) : (
            <ul className="space-y-2">
              {recientes.map((exp) => (
                <li
                  key={exp.id}
                  className="text-sm p-2 rounded hover:bg-slate-50 dark:hover:bg-slate-700 cursor-pointer"
                  onClick={() => navigate('/expedientes')}
                >
                  <div className="font-medium truncate">{exp.caratula}</div>
                  <div className="text-xs text-slate-500">
                    {exp.numero} - {exp.jurisdiccion} - {exp.estado}
                  </div>
                </li>
              ))}
            </ul>
          )}
        </div>

        {/* Proximos vencimientos */}
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5">
          <h2 className="text-lg font-semibold mb-3 flex items-center gap-2">
            <Clock className="w-5 h-5 text-amber-500" />
            Proximos vencimientos
          </h2>
          {proxVencimientos.length === 0 ? (
            <p className="text-sm text-slate-500">Sin vencimientos proximos.</p>
          ) : (
            <ul className="space-y-2">
              {proxVencimientos.map((ev) => (
                <li
                  key={ev.id}
                  className="text-sm p-2 rounded hover:bg-slate-50 dark:hover:bg-slate-700"
                >
                  <div className="font-medium">{ev.titulo}</div>
                  <div className="text-xs text-slate-500">
                    {format(parseISO(ev.fecha), "d 'de' MMMM yyyy", { locale: es })}
                  </div>
                </li>
              ))}
            </ul>
          )}
        </div>

        {/* Conectividad + notas rapidas */}
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5">
          <h2 className="text-lg font-semibold mb-3 flex items-center gap-2">
            {online ? (
              <Wifi className="w-5 h-5 text-green-500" />
            ) : (
              <WifiOff className="w-5 h-5 text-red-500" />
            )}
            Estado de conexion
          </h2>
          <div className="flex items-center gap-2 mb-4">
            <span
              className={`w-3 h-3 rounded-full ${online ? 'bg-green-500' : 'bg-red-500'}`}
            />
            <span className="text-sm">{online ? 'En linea' : 'Sin conexion'}</span>
          </div>
          <h3 className="text-sm font-semibold mb-2 flex items-center gap-2">
            <StickyNote className="w-4 h-4 text-yellow-500" />
            Notas rapidas
          </h3>
          <textarea
            value={nota}
            onChange={(e) => saveNota(e.target.value)}
            placeholder="Escribi tus notas rapidas aca..."
            className="w-full h-24 text-sm p-2 rounded-lg border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700 resize-none focus:outline-none focus:ring-2 focus:ring-blue-400"
          />
        </div>
      </div>
    </div>
  );
}
